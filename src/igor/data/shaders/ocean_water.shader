<?xml version="1.0"?>
<Igor>
	<ShaderMaterial name="igor.ocean_water" order="300" visibility="Public">
		<States>
			<DepthTest>On</DepthTest>
			<DepthMask>On</DepthMask>
			<Blend>On</Blend>
			<CullFace>Off</CullFace>
		</States>
		<Program>
			<Vertex>
<![CDATA[#version 450

layout(location = 0) in vec3 in_position;
layout(location = 1) in vec3 in_normal;
layout(location = 2) in vec2 in_texcoord0;

uniform mat4 igor_modelViewProjection;
uniform mat4 igor_model;
uniform sampler2D igor_matTexture0;
uniform float igor_matShininess;
uniform float igor_matAlpha;

out vec3 VertexWorld;
out vec2 WaterUV;

void main()
{
	vec4 worldPos = igor_model * vec4(in_position, 1.0);
	float patchSize = max(igor_matShininess, 1.0);
	float dispRange = max(igor_matAlpha, 1.0);

	WaterUV = worldPos.xz / patchSize;
	vec3 dispEncoded = texture(igor_matTexture0, WaterUV).rgb;
	vec3 disp = (dispEncoded * 2.0 - 1.0) * dispRange;

	vec3 displacedLocal = in_position + disp;
	VertexWorld = (igor_model * vec4(displacedLocal, 1.0)).xyz;
	gl_Position = igor_modelViewProjection * vec4(displacedLocal, 1.0);
}
]]>
			</Vertex>
			<Fragment>
<![CDATA[#version 450

in vec3 VertexWorld;
in vec2 WaterUV;

layout(location = 0) out vec4 out_color;

uniform sampler2D igor_matTexture1;
uniform sampler2D igor_matTexture2;
uniform sampler2D igor_sceneColor;
uniform sampler2D igor_sceneDepth;

uniform vec3 igor_eyePosition;
uniform vec4 igor_viewport;
uniform vec2 igor_cameraClipPlanes;
uniform vec4 igor_waterDepthParams;
uniform vec4 igor_waterShadingParams;
uniform mat4 igor_waterInverseViewProjection;
uniform vec4 igor_waterUnderwaterParams;
uniform vec4 igor_waterTintParams;
uniform vec3 igor_waterSkyReflectionColor;

uniform vec3 igor_matAmbient;
uniform vec3 igor_matDiffuse;
uniform vec3 igor_matSpecular;
uniform vec3 igor_matEmissive;

uniform vec3 igor_lightOrientation;
uniform vec3 igor_lightAmbient;
uniform vec3 igor_lightDiffuse;
uniform vec3 igor_lightSpecular;

float linearizeDepth(float depthSample, float nearPlane, float farPlane)
{
	float zNdc = depthSample * 2.0 - 1.0;
	return (2.0 * nearPlane * farPlane) / (farPlane + nearPlane - zNdc * (farPlane - nearPlane));
}

vec3 reconstructCameraRelative(vec2 uv, float depthSample)
{
	vec4 position = igor_waterInverseViewProjection * vec4(uv * 2.0 - 1.0, depthSample * 2.0 - 1.0, 1.0);
	return position.xyz / position.w;
}

vec2 skyBoxUV(vec3 direction)
{
	vec3 axes = abs(direction);
	vec3 p = direction / max(max(axes.x, axes.y), max(axes.z, 0.0001));
	vec2 origin;
	vec2 local;
	if (axes.y >= axes.x && axes.y >= axes.z)
	{
		local.x = p.x * 0.5 + 0.5;
		if (p.y >= 0.0)
		{
			origin = vec2(0.25, 0.0);
			local.y = 0.5 - p.z * 0.5;
		}
		else
		{
			origin = vec2(0.25, 0.6666);
			local.y = p.z * 0.5 + 0.5;
		}
	}
	else
	{
		origin.y = 0.3333;
		local.y = 0.5 - p.y * 0.5;
		if (axes.x >= axes.z)
		{
			if (p.x < 0.0)
			{
				origin.x = 0.0;
				local.x = 0.5 - p.z * 0.5;
			}
			else
			{
				origin.x = 0.5;
				local.x = p.z * 0.5 + 0.5;
			}
		}
		else if (p.z < 0.0)
		{
			origin.x = 0.25;
			local.x = p.x * 0.5 + 0.5;
		}
		else
		{
			origin.x = 0.75;
			local.x = 0.5 - p.x * 0.5;
		}
	}

	vec2 size = vec2(0.25, 0.3333);
	vec2 inset = min(0.5 / vec2(textureSize(igor_matTexture2, 0)), size * 0.5);
	return origin + clamp(local * size, inset, size - inset);
}

void main()
{
	bool cameraUnderwater = igor_waterUnderwaterParams.x > 0.5;
	if (cameraUnderwater == gl_FrontFacing)
	{
		discard;
	}

	vec4 normalFoam = texture(igor_matTexture1, WaterUV);
	vec3 N = normalize(normalFoam.rgb * 2.0 - 1.0);
	float crestFoam = normalFoam.a;

	vec3 V = normalize(igor_eyePosition - VertexWorld);
	vec3 L = normalize(igor_lightOrientation);
	vec3 H = normalize(L + V);

	float NdotV = max(dot(N, V), 0.0);
	float fresnelBias = clamp(igor_waterShadingParams.y, 0.0, 1.0);
	float fresnelPower = max(igor_waterShadingParams.z, 0.01);
	float fresnel = fresnelBias + (1.0 - fresnelBias) * pow(1.0 - NdotV, fresnelPower);

	float colorAbsorption = max(igor_waterDepthParams.x, 0.01);
	float opacityAbsorption = max(igor_waterDepthParams.y, 0.01);
	float shoreFoamWidth = max(igor_waterDepthParams.z, 0.0);
	float refractionStrength = max(igor_waterDepthParams.w, 0.0);
	float verticalBlend = clamp(igor_waterShadingParams.x, 0.0, 1.0);

	vec2 screenUV = (gl_FragCoord.xy - igor_viewport.xy) / max(igor_viewport.zw, vec2(1.0));
	float nearPlane = max(igor_cameraClipPlanes.x, 0.0001);
	float farPlane = max(igor_cameraClipPlanes.y, nearPlane + 0.01);

	float sceneDepthSample = texture(igor_sceneDepth, screenUV).r;
	float sceneLinearDepth = linearizeDepth(sceneDepthSample, nearPlane, farPlane);
	float waterLinearDepth = linearizeDepth(gl_FragCoord.z, nearPlane, farPlane);
	float rayDepth = max(sceneLinearDepth - waterLinearDepth, 0.0);
	vec3 waterRelative = reconstructCameraRelative(screenUV, gl_FragCoord.z);
	vec3 sceneRelative = reconstructCameraRelative(screenUV, sceneDepthSample);
	float verticalDepth = max(waterRelative.y - sceneRelative.y, 0.0);
	float waterDepth = mix(rayDepth, verticalDepth, verticalBlend);

	float refractScale = clamp(waterDepth / opacityAbsorption, 0.0, 1.0);
	vec2 refractUV = clamp(screenUV + N.xz * refractionStrength * refractScale, vec2(0.001), vec2(0.999));
	float refractedDepthSample = texture(igor_sceneDepth, refractUV).r;
	float refractedSceneDepth = linearizeDepth(refractedDepthSample, nearPlane, farPlane);
	float refractedWaterDepth = refractedSceneDepth - waterLinearDepth;
	vec3 refractedSceneRelative = reconstructCameraRelative(refractUV, refractedDepthSample);
	float refractedVerticalDepth = waterRelative.y - refractedSceneRelative.y;
	float effectiveDepth = mix(max(refractedWaterDepth, 0.0), max(refractedVerticalDepth, 0.0), verticalBlend);
	if (refractedWaterDepth <= 0.0 || (verticalBlend > 0.0 && refractedVerticalDepth <= 0.0))
	{
		refractUV = screenUV;
		effectiveDepth = waterDepth;
	}

	vec3 underwaterColor = texture(igor_sceneColor, refractUV).rgb;

	vec3 deepColor = igor_matAmbient;
	vec3 shallowColor = igor_matDiffuse;
	vec3 skyReflect = igor_lightDiffuse * 0.8 + vec3(0.2, 0.35, 0.55);
	if (igor_waterTintParams.z > 0.5)
	{
		vec3 reflection = reflect(-V, N);
		reflection.y = abs(reflection.y);
		skyReflect = textureLod(igor_matTexture2, skyBoxUV(reflection), 0.0).rgb;
	}
	else if (igor_waterTintParams.w > 0.5)
	{
		skyReflect = igor_waterSkyReflectionColor;
	}

	float colorFactor = 1.0 - exp(-effectiveDepth / colorAbsorption);
	vec3 waterBase = mix(shallowColor, deepColor, clamp(colorFactor, 0.0, 1.0));
	float diffuseFactor = max(dot(N, L), 0.0);
	vec3 litWater = waterBase * (igor_lightAmbient * 0.4 + igor_lightDiffuse * diffuseFactor * 0.6);

	float underwaterVisibility = exp(-effectiveDepth / opacityAbsorption);
	vec3 positiveShallow = max(shallowColor, vec3(0.0));
	float shallowPeak = max(max(positiveShallow.r, positiveShallow.g), positiveShallow.b);
	vec3 shallowFilter = shallowPeak > 0.0001 ? positiveShallow / shallowPeak : vec3(1.0);
	// Color filtering acts on light travelling down to the seafloor and back, much sooner than the shallow-to-deep transition.
	float seafloorTintDistance = max(igor_waterTintParams.y, 0.01);
	float tintAmount = 1.0 - exp(-effectiveDepth / seafloorTintDistance);
	float floorLuminance = dot(underwaterColor, vec3(0.30, 0.59, 0.11));
	vec3 filteredFloor = mix(underwaterColor, vec3(floorLuminance), tintAmount) * mix(vec3(1.0), shallowFilter, tintAmount);
	vec3 bodyColor = mix(litWater, filteredFloor, underwaterVisibility);
	vec3 surfaceColor = mix(bodyColor, skyReflect, fresnel * 0.75);

	float spec = pow(max(dot(N, H), 0.0), 128.0);
	vec3 specular = igor_matSpecular * igor_lightSpecular * spec;

	float shoreFoam = 0.0;
	if (shoreFoamWidth > 0.0)
	{
		float edgeFactor = 1.0 - smoothstep(0.0, shoreFoamWidth, verticalDepth);
		float contactFade = smoothstep(0.0, min(shoreFoamWidth * 0.2, 0.1), verticalDepth);
		float waveMod = clamp(0.65 + 0.35 * (N.x + N.z) + crestFoam * 0.5, 0.3, 1.0);
		shoreFoam = contactFade * edgeFactor * waveMod;
	}
	float totalFoam = clamp(max(crestFoam * 0.75, shoreFoam), 0.0, 1.0);

	vec3 foamColor = igor_matEmissive;
	vec3 finalColor = mix(surfaceColor + specular, foamColor, totalFoam);

	if (cameraUnderwater)
	{
		float cosIncidence = clamp(dot(-N, V), 0.0, 1.0);
		float snellWindow = smoothstep(0.62, 0.72, cosIncidence);
		vec3 refractedSky = texture(igor_sceneColor, screenUV).rgb;
		vec3 reflectedWater = deepColor * (igor_lightAmbient * 0.4 + igor_lightDiffuse * 0.3);
		vec3 underside = mix(reflectedWater, refractedSky * 0.8, snellWindow);

		float fogDistance = max(igor_waterUnderwaterParams.y, 0.01);
		float surfaceDistance = length(waterRelative);
		float fogAmount = 1.0 - exp(-surfaceDistance / fogDistance);
		float fogTint = 1.0 - exp(-surfaceDistance / colorAbsorption);
		vec3 fogColor = mix(shallowColor, deepColor, clamp(fogTint, 0.0, 1.0)) * (igor_lightAmbient * 0.4 + igor_lightDiffuse * 0.6);
		out_color = vec4(mix(underside, fogColor, fogAmount), 1.0);
		return;
	}

	float edgeFadeDistance = igor_waterTintParams.x;
	float edgeAlpha = 1.0;
	if (edgeFadeDistance > 0.0)
	{
		edgeAlpha = smoothstep(0.0, edgeFadeDistance, verticalDepth);
	}

	// Fade all surface effects, including crest foam, out toward the original seafloor at the waterline.
	vec3 waterlineColor = texture(igor_sceneColor, screenUV).rgb;
	out_color = vec4(mix(waterlineColor, finalColor, edgeAlpha), 1.0);
}
]]>
			</Fragment>
		</Program>
	</ShaderMaterial>
</Igor>

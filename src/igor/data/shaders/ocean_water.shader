<?xml version="1.0"?>
<Igor>
	<ShaderMaterial name="igor.ocean_water" visibility="Public">
		<States>
			<DepthTest>On</DepthTest>
			<Blend>Off</Blend>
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
uniform vec3 igor_eyePosition;

uniform vec3 igor_matAmbient;
uniform vec3 igor_matDiffuse;
uniform vec3 igor_matSpecular;
uniform vec3 igor_matEmissive;

uniform vec3 igor_lightOrientation;
uniform vec3 igor_lightAmbient;
uniform vec3 igor_lightDiffuse;
uniform vec3 igor_lightSpecular;

void main()
{
	vec4 normalFoam = texture(igor_matTexture1, WaterUV);
	vec3 N = normalize(normalFoam.rgb * 2.0 - 1.0);
	float foam = normalFoam.a;

	vec3 V = normalize(igor_eyePosition - VertexWorld);
	vec3 L = normalize(igor_lightOrientation);
	vec3 H = normalize(L + V);

	float NdotV = max(dot(N, V), 0.0);
	float fresnel = 0.02 + 0.98 * pow(1.0 - NdotV, 5.0);

	vec3 deepColor = igor_matAmbient;
	vec3 shallowColor = igor_matDiffuse;
	vec3 skyReflect = igor_lightDiffuse * 0.8 + vec3(0.2, 0.35, 0.55);

	vec3 waterBase = mix(deepColor, shallowColor, clamp(NdotV, 0.0, 1.0));
	float diffuseFactor = max(dot(N, L), 0.0);
	vec3 litWater = waterBase * (igor_lightAmbient * 0.4 + igor_lightDiffuse * diffuseFactor * 0.6);
	vec3 surfaceColor = mix(litWater, skyReflect, fresnel * 0.75);

	float spec = pow(max(dot(N, H), 0.0), 128.0);
	vec3 specular = igor_matSpecular * igor_lightSpecular * spec;

	vec3 foamColor = igor_matEmissive;
	vec3 finalColor = mix(surfaceColor + specular, foamColor, clamp(foam * 0.75, 0.0, 1.0));

	out_color = vec4(finalColor, 1.0);
}
]]>
			</Fragment>
		</Program>
	</ShaderMaterial>
</Igor>

<?xml version="1.0"?>
<Igor>
	<ShaderMaterial name="igor.underwater_fog" order="300" visibility="Public">
		<States>
			<DepthTest>Off</DepthTest>
			<DepthMask>Off</DepthMask>
			<Blend>Off</Blend>
			<CullFace>Off</CullFace>
		</States>
		<Program>
			<Vertex>
<![CDATA[#version 450

layout(location = 0) in vec3 in_position;

void main()
{
	gl_Position = vec4(in_position.xy, 0.0, 1.0);
}
]]>
			</Vertex>
			<Fragment>
<![CDATA[#version 450

layout(location = 0) out vec4 out_color;

uniform sampler2D igor_sceneColor;
uniform sampler2D igor_sceneDepth;

uniform vec4 igor_viewport;
uniform vec2 igor_cameraClipPlanes;
uniform vec4 igor_waterDepthParams;
uniform mat4 igor_waterInverseViewProjection;

uniform vec3 igor_matAmbient;
uniform vec3 igor_matDiffuse;
uniform vec3 igor_matSpecular;
uniform vec3 igor_matEmissive;
uniform float igor_matShininess;
uniform float igor_matAlpha;

uniform vec3 igor_lightOrientation;
uniform vec3 igor_lightAmbient;
uniform vec3 igor_lightDiffuse;
uniform vec3 igor_lightSpecular;

vec3 reconstructCameraRelative(vec2 uv, float depthSample)
{
	vec4 position = igor_waterInverseViewProjection * vec4(uv * 2.0 - 1.0, depthSample * 2.0 - 1.0, 1.0);
	return position.xyz / position.w;
}

void main()
{
	float colorAbsorption = max(igor_waterDepthParams.x, 0.01);
	float fogDistance = max(igor_waterDepthParams.z, 0.01);

	vec2 screenUV = (gl_FragCoord.xy - igor_viewport.xy) / max(igor_viewport.zw, vec2(1.0));
	float depthSample = texture(igor_sceneDepth, screenUV).r;
	vec3 sceneRelative = reconstructCameraRelative(screenUV, depthSample);
	float distance = length(sceneRelative);

	vec3 sceneColor = texture(igor_sceneColor, screenUV).rgb;
	vec3 deepColor = igor_matAmbient;
	vec3 shallowColor = igor_matDiffuse;

	float fogAmount = 1.0 - exp(-distance / fogDistance);
	float tintAmount = 1.0 - exp(-distance / colorAbsorption);
	vec3 fogColor = mix(shallowColor, deepColor, clamp(tintAmount, 0.0, 1.0));
	out_color = vec4(mix(sceneColor, fogColor, fogAmount), 1.0);
}
]]>
			</Fragment>
		</Program>
	</ShaderMaterial>
</Igor>

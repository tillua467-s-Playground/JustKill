#version 100

precision mediump float;

// Input vertex attributes (from vertex shader)
varying vec3 fragPosition;
varying vec2 fragTexCoord;
varying vec4 fragColor;
varying vec3 fragNormal;

// Input uniform values
uniform sampler2D texture0;
uniform vec4 colDiffuse;
uniform vec3 lightPos;

const float lightRadius = 5.0;        // how far the light reaches
const float ambient = 0.05;           // 0.0 = pitch black outside the light
const vec3 lightColor = vec3(1.0, 0.85, 0.6);

void main()
{
    vec4 texelColor = texture2D(texture0, fragTexCoord);
    vec4 texel = texture2D(texture0, fragTexCoord) * colDiffuse;

    vec3 toLight = lightPos - fragPosition;
    float dist = length(toLight);
    float falloff = clamp(1.0 - dist/lightRadius, 0.0, 1.0);
    falloff *= falloff;
    float facing = max(dot(normalize(fragNormal), toLight/max(dist, 0.001)), 0.0);

    vec3 light = vec3(ambient) + lightColor * falloff*(0.5 + facing);
    gl_FragColor = vec4(texel.rgb * light, texel.a);
}
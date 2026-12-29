#version 100

precision mediump float;

varying vec3 fragPosition;     // relative to the gun camera, which sits at 0,0,0
varying vec2 fragTexCoord;
varying vec3 fragNormal;

uniform sampler2D texture0;    // plain white if the model has no texture
uniform vec4 colDiffuse;
uniform float brightness;

void main()
{
    vec4 tex = texture2D(texture0, fragTexCoord);
    vec3 base = tex.rgb * pow(colDiffuse.rgb, vec3(1.0/2.2));

    vec3 n = normalize(fragNormal);
    vec3 v = normalize(-fragPosition);
    if (dot(n, v) < 0.0) n = -n;

    vec3 l = normalize(vec3(-0.4, 0.8, 0.5));
    float diffuse = max(dot(n, l), 0.0);
    float shine = pow(max(dot(n, normalize(l + v)), 0.0), 24.0);
    float rim = pow(1.0 - max(dot(n, v), 0.0), 3.0);

    vec3 color = base*brightness*(0.7 + 0.8*diffuse) + vec3(0.2*shine + 0.15*rim);
    color *= vec3(0.95, 0.83, 0.65);        // warm torch light, to match the dungeon
    color *= clamp(1.4 - 0.5*length(fragPosition), 0.45, 1.0);   // far parts fade into the dark
    gl_FragColor = vec4(color, tex.a * colDiffuse.a);
}
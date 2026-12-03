#version 120
uniform sampler2D texture0;
uniform vec2 textureSize;
void main() {
    vec2 uv = gl_TexCoord[0].xy;
    vec4 base = texture2D(texture0, uv) * gl_Color;
    vec3 glow = vec3(0.0);
    vec2 pixel = 1.0 / textureSize;
    for (int x = -2; x <= 2; ++x) {
        for (int y = -2; y <= 2; ++y) {
            vec3 sampleColor = texture2D(texture0, uv + vec2(x, y) * pixel * 2.0).rgb;
            glow += max(sampleColor - vec3(0.65), vec3(0.0));
        }
    }
    gl_FragColor = vec4(base.rgb + glow * 0.018, base.a);
}

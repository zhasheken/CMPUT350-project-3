// AI-assisted gameplay shader for issue #17; see ABOUT.TXT.
uniform sampler2D texture;
uniform float time;

void main() {
    vec4 pixel = texture2D(texture, gl_TexCoord[0].xy);
    float glow = 0.18 + 0.12 * sin(time * 4.0);
    vec3 warmGlow = vec3(1.0, 0.75, 0.25) * glow * pixel.a;
    gl_FragColor = vec4(pixel.rgb + warmGlow, pixel.a) * gl_Color;
}

// AI-assisted gameplay shader for issue #17; see ABOUT.TXT.
uniform sampler2D texture;
uniform float time;

void main() {
    vec4 pixel = texture2D(texture, gl_TexCoord[0].xy);
    float pulse = 0.96 + 0.04 * sin(time * 8.0);
    gl_FragColor = pixel * gl_Color * pulse;
}

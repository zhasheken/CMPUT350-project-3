// AI-assisted gameplay shader for issue #17; see ABOUT.TXT.
uniform sampler2D texture;

void main() {
    vec4 pixel = texture2D(texture, gl_TexCoord[0].xy);
    gl_FragColor = pixel * gl_Color;
}

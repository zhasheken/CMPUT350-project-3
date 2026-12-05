uniform sampler2D texture;

void main() {
    // tint the sprite red
    vec4 pixel = texture2D(texture, gl_TexCoord[0].xy);
    gl_FragColor = gl_Color * pixel * vec4(1.0, 0.6, 0.6, 1.0);
}

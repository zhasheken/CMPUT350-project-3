uniform sampler2D texture;
uniform float time;

void main() {
    vec4 pixel = texture2D(texture, gl_TexCoord[0].xy);
    float brightness = 0.75 + 0.25 * sin(time * 4.0);
    gl_FragColor = gl_Color * pixel * vec4(brightness, brightness, brightness, 1.0);
}

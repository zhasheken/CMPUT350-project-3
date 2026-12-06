uniform sampler2D texture;

void main() {
    vec4 pixel = texture2D(texture, gl_TexCoord[0].xy);
    gl_FragColor = vec4(mix(pixel.rgb, vec3(1.0), gl_Color.a), pixel.a);
}

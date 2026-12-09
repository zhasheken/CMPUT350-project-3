// AI-assisted gameplay shader for issue #17; see ABOUT.TXT.
uniform sampler2D texture;
uniform float fade;

void main() {
    vec4 pixel = texture2D(texture, gl_TexCoord[0].xy);
    vec3 flash = mix(pixel.rgb, vec3(1.0), 0.75 * fade);
    gl_FragColor = vec4(flash, pixel.a) * gl_Color;
}

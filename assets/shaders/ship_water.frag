#version 120
uniform sampler2D texture;
uniform vec3 waterColor;
uniform vec4 curve; // c0, c1, c2, c3
uniform float curve4;
uniform bool mirrored;

void main()
{
    vec2 uv = gl_TexCoord[0].xy;
    vec4 pixel = texture2D(texture, uv);
    float x = mirrored ? 1.0 - uv.x : uv.x;
    // Коэффициенты границы воды задаются отдельно для каждого PNG.
    float waterline = ((((curve4 * x + curve.w) * x
                         + curve.z) * x + curve.y) * x + curve.x);
    float underwater = smoothstep(waterline - 0.002, waterline + 0.002, uv.y);
    pixel.rgb = mix(pixel.rgb, waterColor, underwater * 0.65);
    pixel.a *= mix(1.0, 0.85, underwater);
    gl_FragColor = gl_Color * pixel;
}

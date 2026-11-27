#version 120

uniform sampler2D texture;
uniform vec3 waterColor;
uniform bool mirrored;

void main()
{
    vec2 uv = gl_TexCoord[0].xy;
    vec4 pixel = texture2D(texture, uv);

    float x = mirrored ? 1.0 - uv.x : uv.x;

    // Граница нижней части корпуса этого линкора.
    float waterline =
    -0.993258 * x * x * x * x
    + 1.885152 * x * x * x
    - 1.546440 * x * x
    + 1.460657 * x
    + 0.157602;

    // Плавный переход через границу воды.
    float underwater = smoothstep(
            waterline - 0.002,
            waterline + 0.002,
            uv.y
    );

    // Под водой добавляем оттенок воды.
    pixel.rgb = mix(
            pixel.rgb,
            waterColor,
            underwater * 0.65
    );

    // Подводную часть делаем немного прозрачной.
    pixel.a *= mix(1.0, 0.85, underwater);

    gl_FragColor = gl_Color * pixel;
}
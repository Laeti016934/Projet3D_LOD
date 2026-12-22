#version 330 core
//Uniforms
uniform vec3 u_light1Orientation;
uniform vec3 u_light1Ambient;
uniform vec3 u_light1Diffuse;
uniform vec3 u_light1Specular;
uniform bool u_light1Enabled;

uniform bool u_lodDitherEnabled;
uniform bool u_lodAlphaEnabled;
uniform int u_lodCrossFadePass;
uniform float u_lodCrossFadeFactor;

uniform float u_objectHighlightStrength;

in vec3 vs_position;
in vec3 vs_normal;

out vec4 FragColor;


float lodNoise(vec2 pixel)
{
    vec3 p3 = fract(vec3(pixel.xyx) * 0.1031);
    p3 += dot(p3, p3.yzx + 33.33);
    return fract((p3.x + p3.y) * p3.z);
}


void main()
{
    float fragmentAlpha = 1.0;

    if (u_lodDitherEnabled)
    {
        float noise = lodNoise(gl_FragCoord.xy);

        if (u_lodCrossFadePass == 0)
        {
            if (noise < u_lodCrossFadeFactor)
                discard;
        }
        else if (noise >= u_lodCrossFadeFactor)
        {
            discard;
        }
    }
    else if (u_lodAlphaEnabled)
    {
        fragmentAlpha = u_lodCrossFadePass == 0
                      ? 1.0 - u_lodCrossFadeFactor
                      : u_lodCrossFadeFactor;
    }

    FragColor = vec4(u_light1Ambient, fragmentAlpha);

    vec3 N = normalize(vs_normal.xyz);
    vec3 L = normalize(-vs_position);

    vec3 color = u_light1Ambient * vec3(1.0, 1.0, 1.0);
    vec3 diffuseColor, specularColor;

    if (u_light1Enabled)
    {
        // Diffuse
        float diffuse = max(dot(N, L), 0.0);

        // Specular
        vec3 V = normalize(-vs_position.xyz);
        vec3 R = reflect(-L, N);

        float specular = pow(max(dot(V, R), 0.0), 32.0);

        diffuseColor = diffuse * u_light1Diffuse;
        specularColor = specular * u_light1Specular;

        color += diffuseColor;
        color += specularColor;
    }

    // Temporary object highlight
    const vec3 highlightColor = vec3(1.0, 0.55, 0.08);

    color = mix(
        color,
        highlightColor,
        0.6 * u_objectHighlightStrength
    );

    FragColor = vec4(color, fragmentAlpha);
}
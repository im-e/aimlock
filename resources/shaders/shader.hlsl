//default lit shader: one directional light (the sun), a bit of ambient, and a blinn-phong highlight

cbuffer PerObject : register(b0) //root index 0, vertex shader
{
    row_major float4x4 WVP;   //model -> clip space
    row_major float4x4 World; //model -> world
    row_major float4x4 NormalMatrix; //inverse transpose of World, worked out on the cpu, keeps normals at right angles to the surface under non-uniform scale
    float4 objectColour; //tint multiplied into the albedo, white = the texture as it is
    float2 uvScale;      //how many times the texture repeats across each face (temporary until the level loader's box sets uvs from size)
};

cbuffer PerFrame : register(b1) //root index 1, pixel shader
{
    float3 lightDirection;  //world space direction the light travels in (away from the sun), normalised
    float ambient;          //0-1, how lit the side facing away from the light is
    float3 lightColour;
    float specularStrength; //0-1, how bright the highlight is
    float3 cameraPosition;  //world space
    float shininess;        //higher = smaller, tighter highlight
};

//material table (root index 2). views are sRGB for albedo, so sampling already gives linear colour
Texture2D albedoMap : register(t0);
Texture2D normalMap : register(t1); //bound but not read until normal mapping goes in

SamplerState anisotropicWrap : register(s0); //static sampler in the root signature, 16x anisotropic + mips

//has to match Mesh::inputLayout()
struct VSInput
{
    float3 position : POSITION;
    float3 normal : NORMAL;
    float4 tangent : TANGENT;    //xyz = direction u increases, w = bitangent handedness
    float2 texCoords : TEXCOORD; //tu, tv
};

//interpolated across each triangle on the way to the pixel shader
struct PSInput
{
    float4 position : SV_POSITION;
    float3 worldPos : WORLDPOS;
    float3 normal : NORMAL;
    float4 tangent : TANGENT;
    float2 texCoords : TEXCOORD;
    float4 colour : COLOUR;
};

PSInput VSMain(VSInput input)
{
    PSInput output;
    output.position = mul(WVP, float4(input.position, 1.0f));
    output.worldPos = mul(World, float4(input.position, 1.0f)).xyz;

    //normals use the inverse transpose of World, otherwise non-uniform scale tilts them off the surface
    //only the top left 3x3, since a direction shouldn't be moved by the translation
    //it can change the length, but the pixel shader normalises it anyway
    output.normal = mul((float3x3)NormalMatrix, input.normal);

    //the tangent lies along the surface rather than sticking out of it, so it's turned by World itself, like a point would be
    //w isn't a direction, it just says which way the bitangent points, so it's passed through untouched
    output.tangent.xyz = mul((float3x3)World, input.tangent.xyz);
    output.tangent.w = input.tangent.w;
    output.texCoords = input.texCoords * uvScale; //wrap addressing repeats it past 1

    output.colour = objectColour;
    return output;
}

float4 PSMain(PSInput input) : SV_TARGET
{
    //interpolation shortens the normal, so it needs normalising again
    float3 N = normalize(input.normal);
    float3 L = -lightDirection;                            //surface -> light
    float3 V = normalize(cameraPosition - input.worldPos); //surface -> camera

    float diffuse = saturate(dot(N, L));

    //blinn-phong uses the halfway vector between the light and the eye instead of reflecting the light
    float3 H = normalize(L + V);
    float specular = pow(saturate(dot(N, H)), shininess);
    if (diffuse <= 0.0f)
        specular = 0.0f; //no highlight on the side facing away from the light

    //the albedo view is sRGB, so the hardware has already turned it into linear values the lighting can use,
    //and the sRGB backbuffer turns the result back on the way out
    float4 albedo = albedoMap.Sample(anisotropicWrap, input.texCoords) * input.colour;

    float3 colour = albedo.rgb * (ambient + diffuse * lightColour)
                  + specularStrength * specular * lightColour;
    return float4(colour, albedo.a);
}

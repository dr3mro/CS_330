#version 410 core

struct Material 
{
    vec3 ambientColor;
    float ambientStrength;
    vec3 diffuseColor;
    vec3 specularColor;
    float shininess;
}; 

struct LightSource 
{
    vec3 position;	
    vec3 ambientColor;
    vec3 diffuseColor;
    vec3 specularColor;
    float focalStrength;
    float specularIntensity;
    int lightType;        // 0 = point, 1 = directional, 2 = spot
    vec3 direction;       // used by directional and spot lights
    float cutOff;         // cosine of the spot inner angle
    float outerCutOff;    // cosine of the spot outer angle
};

#define TOTAL_LIGHTS 4

in vec3 fragmentPosition;
in vec3 fragmentVertexNormal;
in vec2 fragmentTextureCoordinate;

out vec4 outFragmentColor;

uniform bool bUseTexture=false;
uniform bool bUseLighting=false;
uniform vec4 objectColor = vec4(1.0f);
uniform sampler2D objectTexture;

uniform sampler2D objectTexture2;
uniform bool bUseTexture2 = false;
uniform float textureMix = 0.0;

uniform vec3 viewPosition;
uniform vec2 UVscale = vec2(1.0f, 1.0f);
uniform LightSource lightSources[TOTAL_LIGHTS];
uniform Material material;

// function prototypes
vec3 CalcLightSource(LightSource light, vec3 lightNormal, vec3 vertexPosition, vec3 viewDirection);

vec4 GetTextureColor();

void main()
{
   if(bUseLighting == true)
   {
      // properties
      vec3 lightNormal = normalize(fragmentVertexNormal);
      vec3 viewDirection = normalize(viewPosition - fragmentPosition);
      vec3 phongResult = vec3(0.0f);

      for(int i = 0; i < TOTAL_LIGHTS; i++)
      {
         phongResult += CalcLightSource(lightSources[i], lightNormal, fragmentPosition, viewDirection); 
      }   
    
      if(bUseTexture == true)
      {
         //vec4 textureColor = texture(objectTexture, fragmentTextureCoordinate * UVscale);
		 vec4 textureColor = GetTextureColor();
         outFragmentColor = vec4(phongResult * textureColor.xyz, 1.0);
      }
      else
      {
         outFragmentColor = vec4(phongResult * objectColor.xyz, objectColor.w);
      }
   }
   else 
   {
      if(bUseTexture == true)
      {
         //outFragmentColor = texture(objectTexture, fragmentTextureCoordinate * UVscale);
		 outFragmentColor = GetTextureColor();
      }
      else
      {
         outFragmentColor = objectColor;
      }
   }
}

// calculates Phong lighting for a point, directional or spot light
vec3 CalcLightSource(LightSource light, vec3 lightNormal, vec3 vertexPosition, vec3 viewDirection)
{
   // ambient
   vec3 ambient = light.ambientColor + (material.ambientColor * material.ambientStrength);

   // direction from the surface toward the light
   vec3 lightDirection;
   if(light.lightType == 1)
   {
      lightDirection = normalize(-light.direction);
   }
   else
   {
      lightDirection = normalize(light.position - vertexPosition);
   }

   // spot light: fade out between the inner and outer cone angles
   float spotFactor = 1.0;
   if(light.lightType == 2)
   {
      float theta = dot(lightDirection, normalize(-light.direction));
      float epsilon = light.cutOff - light.outerCutOff;
      spotFactor = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);
   }

   // diffuse, tinted by the light color
   float impact = max(dot(lightNormal, lightDirection), 0.0);
   vec3 diffuse = impact * material.diffuseColor * light.diffuseColor;

   // specular, tinted by the light color
   vec3 reflectDir = reflect(-lightDirection, lightNormal);
   float specularComponent = pow(max(dot(viewDirection, reflectDir), 0.0), light.focalStrength);
   vec3 specular = (light.specularIntensity * material.shininess) * specularComponent
                   * material.specularColor * light.specularColor;

   return(ambient + (diffuse + specular) * spotFactor);
}

// samples the base texture and, when enabled, mixes in a second texture
vec4 GetTextureColor()
{
   vec2 uv = fragmentTextureCoordinate * UVscale;
   vec4 baseColor = texture(objectTexture, uv);
   if(bUseTexture2 == true)
   {
      baseColor = mix(baseColor, texture(objectTexture2, uv), textureMix);
   }
   return baseColor;
}
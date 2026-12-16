///////////////////////////////////////////////////////////////////////////////
// shadermanager.cpp
// ============
// manage the loading and rendering of 3D scenes
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//	Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"
#include "GLFW/glfw3.h"
#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif

#include <glm/gtx/transform.hpp>

// declaration of global variables
namespace
{
	const char* g_ModelName = "model";
	const char* g_ColorValueName = "objectColor";
	const char* g_TextureValueName = "objectTexture";
	const char* g_UseTextureName = "bUseTexture";
	const char* g_UseLightingName = "bUseLighting";
}

/***********************************************************
 *  SceneManager()
 *
 *  The constructor for the class
 ***********************************************************/
SceneManager::SceneManager(ShaderManager *pShaderManager)
{
	m_pShaderManager = pShaderManager;
	m_basicMeshes = new ShapeMeshes();
	m_loadedTextures = 0;
}

/***********************************************************
 *  ~SceneManager()
 *
 *  The destructor for the class
 ***********************************************************/
SceneManager::~SceneManager()
{
	m_pShaderManager = NULL;
	delete m_basicMeshes;
	m_basicMeshes = NULL;

	// Clear shaders from memory
	DestroyGLTextures();
}

/***********************************************************
 *  CreateGLTexture()
 *
 *  This method is used for loading textures from image files,
 *  configuring the texture mapping parameters in OpenGL,
 *  generating the mipmaps, and loading the read texture into
 *  the next available texture slot in memory.
 ***********************************************************/
bool SceneManager::CreateGLTexture(const char* filename, std::string tag)
{
	if (m_loadedTextures >= 16) return false;

	int width = 0;
	int height = 0;
	int colorChannels = 0;
	GLuint textureID = 0;

	// indicate to always flip images vertically when loaded
	stbi_set_flip_vertically_on_load(true);

	// try to parse the image data from the specified image file
	unsigned char* image = stbi_load(
		filename,
		&width,
		&height,
		&colorChannels,
		0);

	// if the image was successfully read from the image file
	if (image)
	{
		std::cout << "Successfully loaded image:" << filename << ", width:" << width << ", height:" << height << ", channels:" << colorChannels << std::endl;

		glGenTextures(1, &textureID);
		glBindTexture(GL_TEXTURE_2D, textureID);

		// set the texture wrapping parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		// set texture filtering parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		// tightly packed rows: needed for widths that are not a multiple of 4 (e.g. 1365 x 3 channels)
		glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

		// if the loaded image is in RGB format
		if (colorChannels == 3)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
		// if the loaded image is in RGBA format - it supports transparency
		else if (colorChannels == 4)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
		else
		{
			std::cout << "Not implemented to handle image with " << colorChannels << " channels" << std::endl;
			stbi_image_free(image);              // free CPU image data
			glBindTexture(GL_TEXTURE_2D, 0);     // unbind
			glDeleteTextures(1, &textureID);     // release GPU texture
			return false;
		}

		// generate the texture mipmaps for mapping textures to lower resolutions
		glGenerateMipmap(GL_TEXTURE_2D);

		// free the image data from local memory
		stbi_image_free(image);
		glBindTexture(GL_TEXTURE_2D, 0); // Unbind the texture

		// register the loaded texture and associate it with the special tag string
		m_textureIDs[m_loadedTextures].ID = textureID;
		m_textureIDs[m_loadedTextures].tag = tag;
		m_loadedTextures++;

		return true;
	}

	std::cout << "Could not load image:" << filename << std::endl;

	// Error loading the image
	return false;
}

/***********************************************************
 *  BindGLTextures()
 *
 *  This method is used for binding the loaded textures to
 *  OpenGL texture memory slots.  There are up to 16 slots.
 ***********************************************************/
void SceneManager::BindGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		// bind textures on corresponding texture units
		glActiveTexture(GL_TEXTURE0 + i);
		glBindTexture(GL_TEXTURE_2D, m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  DestroyGLTextures()
 *
 *  This method is used for freeing the memory in all the
 *  used texture memory slots.
 ***********************************************************/
void SceneManager::DestroyGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		glDeleteTextures(1, &m_textureIDs[i].ID);
	}
	// reset the count so a second call cannot delete the same IDs again
	m_loadedTextures = 0;
}

/***********************************************************
 *  FindTextureID()
 *
 *  This method is used for getting an ID for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureID(std::string tag)
{
	int textureID = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureID = m_textureIDs[index].ID;
			bFound = true;
		}
		else
			index++;
	}

	return(textureID);
}

/***********************************************************
 *  FindTextureSlot()
 *
 *  This method is used for getting a slot index for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureSlot(std::string tag)
{
	int textureSlot = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureSlot = index;
			bFound = true;
		}
		else
			index++;
	}

	return(textureSlot);
}

/***********************************************************
 *  FindMaterial()
 *
 *  This method is used for getting a material from the previously
 *  defined materials list that is associated with the passed in tag.
 ***********************************************************/
bool SceneManager::FindMaterial(std::string tag, OBJECT_MATERIAL& material)
{
	if (m_objectMaterials.size() == 0)
	{
		return(false);
	}

	int index = 0;
	bool bFound = false;
	while ((index < m_objectMaterials.size()) && (bFound == false))
	{
		if (m_objectMaterials[index].tag.compare(tag) == 0)
		{
			bFound = true;
			material.ambientColor = m_objectMaterials[index].ambientColor;
			material.ambientStrength = m_objectMaterials[index].ambientStrength;
			material.diffuseColor = m_objectMaterials[index].diffuseColor;
			material.specularColor = m_objectMaterials[index].specularColor;
			material.shininess = m_objectMaterials[index].shininess;
		}
		else
		{
			index++;
		}
	}

	return(bFound);
}

/***********************************************************
 *  SetTransformations()
 *
 *  This method is used for setting the transform buffer
 *  using the passed in transformation values.
 ***********************************************************/
void SceneManager::SetTransformations(
	glm::vec3 scaleXYZ,
	float XrotationDegrees,
	float YrotationDegrees,
	float ZrotationDegrees,
	glm::vec3 positionXYZ,
	glm::mat4 parentTransform)
{
	// variables for this method
	glm::mat4 modelView;
	glm::mat4 scale;
	glm::mat4 rotationX;
	glm::mat4 rotationY;
	glm::mat4 rotationZ;
	glm::mat4 translation;

	// set the scale value in the transform buffer
	scale = glm::scale(scaleXYZ);
	// set the rotation values in the transform buffer
	rotationX = glm::rotate(glm::radians(XrotationDegrees), glm::vec3(1.0f, 0.0f, 0.0f));
	rotationY = glm::rotate(glm::radians(YrotationDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
	rotationZ = glm::rotate(glm::radians(ZrotationDegrees), glm::vec3(0.0f, 0.0f, 1.0f));
	// set the translation value in the transform buffer
	translation = glm::translate(positionXYZ);
	modelView = parentTransform * translation * rotationX * rotationY * rotationZ * scale;


	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setMat4Value(g_ModelName, modelView);
	}
}

/***********************************************************
 *  SetShaderColor()
 *
 *  This method is used for setting the passed in color
 *  into the shader for the next draw command
 ***********************************************************/
void SceneManager::SetShaderColor(
	float redColorValue,
	float greenColorValue,
	float blueColorValue,
	float alphaValue)
{
	// variables for this method
	glm::vec4 currentColor;

	currentColor.r = redColorValue;
	currentColor.g = greenColorValue;
	currentColor.b = blueColorValue;
	currentColor.a = alphaValue;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, false);
		m_pShaderManager->setVec4Value(g_ColorValueName, currentColor);
	}
}

/***********************************************************
 *  SetShaderTexture()
 *
 *  This method is used for setting the texture data
 *  associated with the passed in ID into the shader.
 ***********************************************************/
void SceneManager::SetShaderTexture(std::string textureTag)
{
	if (NULL != m_pShaderManager)
	{
		// turn the second texture off; call SetShaderTexture2 afterwards to enable it
		m_pShaderManager->setIntValue("bUseTexture2", false);

		int textureSlot = FindTextureSlot(textureTag);

		if (textureSlot >= 0)
		{
			m_pShaderManager->setIntValue(g_UseTextureName, true);
			m_pShaderManager->setSampler2DValue(g_TextureValueName, textureSlot);
		}
		else
		{
			std::cerr << "Texture tag not found: " << textureTag << std::endl;
			m_pShaderManager->setIntValue(g_UseTextureName, false);
		}
	}
}

/***********************************************************
 *  SetTextureUVScale()
 *
 *  This method is used for setting the texture UV scale
 *  values into the shader.
 ***********************************************************/
void SceneManager::SetTextureUVScale(float u, float v)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setVec2Value("UVscale", glm::vec2(u, v));
	}
}

/***********************************************************
 *  SetShaderMaterial()
 *
 *  This method is used for passing the material values
 *  into the shader.
 ***********************************************************/
void SceneManager::SetShaderMaterial(
	std::string materialTag)
{
	if (m_objectMaterials.size() > 0)
	{
		OBJECT_MATERIAL material;
		bool bReturn = false;

		bReturn = FindMaterial(materialTag, material);
		if (bReturn == true)
		{
			m_pShaderManager->setVec3Value("material.ambientColor", material.ambientColor);
			m_pShaderManager->setFloatValue("material.ambientStrength", material.ambientStrength);
			m_pShaderManager->setVec3Value("material.diffuseColor", material.diffuseColor);
			m_pShaderManager->setVec3Value("material.specularColor", material.specularColor);
			m_pShaderManager->setFloatValue("material.shininess", material.shininess);
		}
	}
}

/***********************************************************
 *  RenderPlaneMesh()
 *
 *  This method is used to render the wooden tabletop
 *
 ***********************************************************/

void SceneManager::RenderPlaneMesh()
{
	// declare the variables for the transformations
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	/*** Set needed transformations before drawing the basic mesh.  ***/
	/*** This same ordering of code should be used for transforming ***/
	/*** and drawing all the basic 3D shapes.						***/
	/******************************************************************/
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(30.0f, 1.0f, 20.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, 0.0f, 0.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// set the shader material and texture for the plane mesh
 	SetShaderTexture("rusticwood");
	SetTextureUVScale(3.0f, 2.0f);
	SetShaderMaterial("floor");
	

	// draw the mesh with transformation values
	m_basicMeshes->DrawPlaneMesh();
	/****************************************************************/
}


/***********************************************************
 *  RenderTableMatMesh()
 *
 *  This method is used for rendering the Table Mat
 *
 ***********************************************************/

void SceneManager::RenderTableMatMesh()
{
	// declare the variables for the transformations
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(4.5f, 1.0f, 4.5f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 45.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(4.35f, 0.05f, 6.35f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// set the shader material and texture for the table mat mesh
	SetShaderTexture("fabric");
	SetTextureUVScale(6.0f, 9.0f);
	SetShaderMaterial("matte");

	// draw the mesh with transformation values
	m_basicMeshes->DrawPlaneMesh();
}
/***********************************************************
 *  RenderMug()
 *
 *  This method is used for rendering a complete mug built from
 *  several meshes (coaster, cup, handle, coffee, steam). The
 *  position and Y rotation move the whole mug, so it can be
 *  reused anywhere in the scene.
 ***********************************************************/
void SceneManager::RenderMug(glm::vec3 position, float rotationYDegrees)
{
	// parent transform that moves and spins every part together
	glm::mat4 parent = glm::translate(position) *
		glm::rotate(glm::radians(rotationYDegrees), glm::vec3(0.0f, 1.0f, 0.0f));

	// coaster (spans y 0.05 to 0.20)
	SetTransformations(glm::vec3(2.0f, 0.15f, 2.0f), 0.0f, 0.0f, 0.0f, glm::vec3(0.0f, 0.05f, 0.0f), parent);
	SetShaderTexture("knife_handle");
	SetTextureUVScale(2.0f, 2.0f);
	SetShaderMaterial("glossy");
	m_basicMeshes->DrawCylinderMesh();

	// cup body sits on the coaster (spans y 0.20 to 2.95), two textures mixed in one draw
	SetTransformations(glm::vec3(1.0f, 2.75f, 1.0f), 0.0f, 0.0f, 0.0f, glm::vec3(0.0f, 0.2f, 0.0f), parent);
	SetShaderTexture("abstract");
	SetShaderTexture2("mug", 0.25f);
	SetTextureUVScale(2.0f, 1.0f);
	SetShaderMaterial("glossy");
	m_basicMeshes->DrawCylinderMesh();

	// handle on the side of the cup
	SetTransformations(glm::vec3(0.85f, 0.65f, 1.2f), 0.0f, 0.0f, -90.0f, glm::vec3(1.0f, 1.6f, 0.0f), parent);
	SetShaderTexture("abstract");
	SetShaderTexture2("mug", 0.25f);
	SetTextureUVScale(4.0f, 4.0f);
	SetShaderMaterial("glossy");
	m_basicMeshes->DrawHalfTorusMesh();

	// coffee surface, just above the cup rim (rim y = 2.95)
	SetTransformations(glm::vec3(0.9f, 1.0f, 0.9f), 0.0f, 0.0f, 0.0f, glm::vec3(0.0f, 1.955f, 0.0f), parent);
	SetShaderTexture("coffee_surface");
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderMaterial("matte");
	m_basicMeshes->DrawCylinderMesh();

	// steam: two crossed transparent planes standing on the rim, drawn unlit and last
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glDepthMask(GL_FALSE);
	m_pShaderManager->setBoolValue(g_UseLightingName, false);
	SetShaderTexture("steam");
	SetTextureUVScale(1.0f, 1.0f);
	SetTransformations(glm::vec3(0.5f, 1.0f, 1.2f), -80.0f, 0.0f, 75.0f, glm::vec3(0.0f, 4.05f, 0.0f), parent);
	m_basicMeshes->DrawPlaneMesh();
	SetTransformations(glm::vec3(0.5f, 1.0f, 1.2f), -80.0f, 0.0f, 105.0f, glm::vec3(0.0f, 4.05f, 0.0f), parent);
	m_basicMeshes->DrawPlaneMesh();
	m_pShaderManager->setBoolValue(g_UseLightingName, true);
	glDepthMask(GL_TRUE);
	glDisable(GL_BLEND);
}

/***********************************************************
 *  RenderBook()
 *
 *  This method is used for rendering a complete open book built
 *  from a box (body), two planes (pages, cover) and a cylinder
 *  (spine). The position and Y rotation move the whole book.
 ***********************************************************/
void SceneManager::RenderBook(glm::vec3 position, float rotationYDegrees)
{
	glm::mat4 parent = glm::translate(position) *
		glm::rotate(glm::radians(rotationYDegrees), glm::vec3(0.0f, 1.0f, 0.0f));

	// book body, resting just above the floor (spans y 0.025 to 0.775)
	SetTransformations(glm::vec3(8.0f, 0.75f, 10.0f), 0.0f, 0.0f, 0.0f, glm::vec3(0.0f, 0.4f, 0.0f), parent);
	SetShaderTexture("book_edge");
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderMaterial("matte");
	m_basicMeshes->DrawBoxMesh();

	// pages just above the top of the body
	SetTransformations(glm::vec3(4.0f, 1.0f, 5.0f), 0.0f, 0.0f, 0.0f, glm::vec3(0.0f, 0.8f, 0.0f), parent);
	SetShaderTexture("book_page");
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderMaterial("matte");
	m_basicMeshes->DrawPlaneMesh();

	// cover near the floor, sticking out slightly past the body, two textures mixed in one draw
	SetTransformations(glm::vec3(4.25f, 2.0f, 5.25f), 0.0f, 0.0f, 0.0f, glm::vec3(0.0f, 0.05f, 0.0f), parent);
	SetShaderTexture("book_cover");
	SetShaderTexture2("knife_handle", 0.35f);
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderMaterial("matte");
	m_basicMeshes->DrawPlaneMesh();

	// spine: a slim cylinder along the center crease, running front to back 
	SetTransformations(glm::vec3(0.375f, 8.1f, 0.2f), 0.0f, 0.0f, -90.0f, glm::vec3(-4.05f, 0.4f, 0.0f), parent);
	SetShaderTexture("book_cover");
	SetShaderTexture2("knife_handle", 0.35f);
	SetTextureUVScale(0.5f, 0.25f);
	SetShaderMaterial("matte");
	m_basicMeshes->DrawCylinderMesh();
}

/***********************************************************
 *  PrepareTextures()
 *
 *  This method is used for preparing the textures for the 3D scene
 ***********************************************************/
void SceneManager::PrepareTextures()
{
	 // texture file paths and the tags used to look them up
	 std::pair<std::string, std::string> textureFiles[] = {
		 {"./textures/book_page.jpg", "book_page"},
		 {"./textures/rusticwood.png", "rusticwood"},
		 {"./textures/book_cover.jpg", "book_cover"},
		 {"./textures/knife_handle.jpg", "knife_handle"},
		 {"./textures/mug.jpg", "mug"},
		 {"./textures/fabric.png", "fabric"},
		 {"./textures/coffee_surface.png", "coffee_surface"},
		 {"./textures/book_edge.png", "book_edge"},
		 {"./textures/steam.png", "steam" },
		 {"./textures/abstract.png", "abstract"  }
	 };
	 bool OK = false;
	 for (auto& texture : textureFiles) {
		 OK = CreateGLTexture(texture.first.c_str(), texture.second);
		 if (!OK) {
			 std::cerr << "Failed to load texture: " << texture.first << std::endl;
		 }
	 }
}

/************************************************************
*   DefineObjectMaterials()
*	This method is used for defining the object materials for the 3D scene
************************************************************/

void SceneManager::DefineObjectMaterials()
{
	// floor: wood, very little reflection
	OBJECT_MATERIAL floorMaterial;
	floorMaterial.ambientColor = glm::vec3(0.2f, 0.2f, 0.2f);
	floorMaterial.ambientStrength = 0.15f;
	floorMaterial.diffuseColor = glm::vec3(0.45f, 0.45f, 0.45f);
	floorMaterial.specularColor = glm::vec3(0.05f, 0.05f, 0.05f);
	floorMaterial.shininess = 8.0f;
	floorMaterial.tag = "floor";
	m_objectMaterials.push_back(floorMaterial);

	// matte: book, table mat (no highlight)
	OBJECT_MATERIAL matteMaterial;
	matteMaterial.ambientColor = glm::vec3(0.2f, 0.2f, 0.2f);
	matteMaterial.ambientStrength = 0.15f;
	matteMaterial.diffuseColor = glm::vec3(0.4f, 0.4f, 0.4f);
	matteMaterial.specularColor = glm::vec3(0.0f, 0.0f, 0.0f);
	matteMaterial.shininess = 1.0f;
	matteMaterial.tag = "matte";
	m_objectMaterials.push_back(matteMaterial);

	// glossy: mug, handle and coaster; small bright highlight
	OBJECT_MATERIAL mugMaterial;
	mugMaterial.ambientColor = glm::vec3(0.2f, 0.2f, 0.2f);
	mugMaterial.ambientStrength = 0.15f;
	mugMaterial.diffuseColor = glm::vec3(0.45f, 0.45f, 0.45f);
	mugMaterial.specularColor = glm::vec3(0.7f, 0.7f, 0.7f);
	mugMaterial.shininess = 48.0f;
	mugMaterial.tag = "glossy";
	m_objectMaterials.push_back(mugMaterial);
}

/***********************************************************
 *  SetLightSource()
 *
 *  This method is used for passing one light's values into
 *  the shader. type: 0 = point, 1 = directional, 2 = spot.
 ***********************************************************/
void SceneManager::SetLightSource(int index, int type, glm::vec3 position, glm::vec3 direction,
	glm::vec3 ambient, glm::vec3 diffuse, glm::vec3 specular,
	float focalStrength, float specularIntensity,
	float innerAngleDeg, float outerAngleDeg)
{
	std::string name = "lightSources[" + std::to_string(index) + "].";

	m_pShaderManager->setIntValue(name + "lightType", type);
	m_pShaderManager->setVec3Value(name + "position", position);
	m_pShaderManager->setVec3Value(name + "direction", direction);
	m_pShaderManager->setVec3Value(name + "ambientColor", ambient);
	m_pShaderManager->setVec3Value(name + "diffuseColor", diffuse);
	m_pShaderManager->setVec3Value(name + "specularColor", specular);
	m_pShaderManager->setFloatValue(name + "focalStrength", focalStrength);
	m_pShaderManager->setFloatValue(name + "specularIntensity", specularIntensity);
	m_pShaderManager->setFloatValue(name + "cutOff", glm::cos(glm::radians(innerAngleDeg)));
	m_pShaderManager->setFloatValue(name + "outerCutOff", glm::cos(glm::radians(outerAngleDeg)));
}

/***********************************************************
 *  SetupSceneLights()
 *
 *  This method is used for setting up the lights in the 3D scene
 ***********************************************************/
void SceneManager::SetupSceneLights()
{
	m_pShaderManager->setBoolValue(g_UseLightingName, true);

	// light 0: warm low sun from the left and front (directional)
	SetLightSource(0, 1, glm::vec3(0.0f), glm::vec3(0.8f, -0.35f, -0.45f),
		glm::vec3(0.10f, 0.09f, 0.09f), glm::vec3(1.0f, 0.82f, 0.62f), glm::vec3(1.0f, 0.85f, 0.70f), 32.0f, 0.04f);

	// light 1: soft warm-white lamp above the table (point)
	SetLightSource(1, 0, glm::vec3(-4.0f, 10.0f, 3.0f), glm::vec3(0.0f),
		glm::vec3(0.05f), glm::vec3(0.45f, 0.38f, 0.30f), glm::vec3(0.6f, 0.5f, 0.4f), 32.0f, 0.03f);

	// light 2: tungsten spot light on the mug and coaster (spot)
	SetLightSource(2, 2, glm::vec3(3.2f, 9.0f, 5.0f), glm::vec3(0.0f, -1.0f, 0.0f),
		glm::vec3(0.0f), glm::vec3(0.70f, 0.55f, 0.38f), glm::vec3(0.7f, 0.6f, 0.45f), 32.0f, 0.03f, 18.0f, 32.0f);

	// light 3: cool sky-blue fill from the right and viewer side (point)
	SetLightSource(3, 0, glm::vec3(6.0f, 5.0f, 8.0f), glm::vec3(0.0f),
		glm::vec3(0.03f, 0.04f, 0.06f), glm::vec3(0.28f, 0.34f, 0.48f), glm::vec3(0.0f), 16.0f, 0.0f);
}


/**************************************************************/
/*** STUDENTS CAN MODIFY the code in the methods BELOW for  ***/
/*** preparing and rendering their own 3D replicated scenes.***/
/*** Please refer to the code in the OpenGL sample project  ***/
/*** for assistance.                                        ***/
/**************************************************************/


/***********************************************************
 *  PrepareScene()
 *
 *  This method is used for preparing the 3D scene by loading
 *  the shapes, textures in memory to support the 3D scene 
 *  rendering
 ***********************************************************/
void SceneManager::PrepareScene()
{
	// define the object materials for the 3D scene
	DefineObjectMaterials();

	// setup the lights for the 3D scene
	SetupSceneLights();

	// prepare the textures for the 3D scene
	this->PrepareTextures();

	// bind the loaded textures to texture units
	this->BindGLTextures();

	//load the meshes used in the scene : plane, cylinder, half torus, box
	m_basicMeshes->LoadPlaneMesh();
	m_basicMeshes->LoadCylinderMesh();
	m_basicMeshes->LoadTorusMesh(0.1f);
	m_basicMeshes->LoadBoxMesh();
}

/***********************************************************
 *  RenderScene()
 *
 *  This method is used for rendering the 3D scene by 
 *  transforming and drawing the basic 3D shapes
 ***********************************************************/
void SceneManager::RenderScene()
{
	// the floor and the table mat
	RenderPlaneMesh();
	RenderTableMatMesh();

	// the book and the mug
	RenderBook(glm::vec3(-2.25f, 0.0f, 0.5f), -45.0f);
	RenderMug(glm::vec3(3.2f, 0.0f, 5.0f), 0.0f);
	

}

/***********************************************************
 *  SetShaderTexture2()
 *
 *  This method is used for blending a second texture over
 *  the first one in the shader. mixAmount is 0.0 (first
 *  texture only) to 1.0 (second texture only).
 ***********************************************************/

void SceneManager::SetShaderTexture2(std::string textureTag, float mixAmount)
{
	int slot = FindTextureSlot(textureTag);
	if (NULL != m_pShaderManager && slot >= 0)
	{
		m_pShaderManager->setIntValue("bUseTexture2", true);
		m_pShaderManager->setSampler2DValue("objectTexture2", slot);
		m_pShaderManager->setFloatValue("textureMix", mixAmount);
	}
}
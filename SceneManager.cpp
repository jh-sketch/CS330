///////////////////////////////////////////////////////////////////////////////
// scenemanager.cpp
// ================
// This file contains the implementation of the `SceneManager` class, which is 
// responsible for managing the preparation and rendering of 3D scenes. It 
// handles textures, materials, lighting configurations, and object rendering.
//
// AUTHOR: Brian Battersby
// INSTITUTION: Southern New Hampshire University (SNHU)
// COURSE: CS-330 Computational Graphics and Visualization
//
// INITIAL VERSION: November 1, 2023
// LAST REVISED: December 1, 2024
//
// RESPONSIBILITIES:
// - Load, bind, and manage textures in OpenGL.
// - Define materials and lighting properties for 3D objects.
// - Manage transformations and shader configurations.
// - Render complex 3D scenes using basic meshes.
//
// NOTE: This implementation leverages external libraries like `stb_image` for 
// texture loading and GLM for matrix and vector operations.
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif

#define GLM_ENABLE_EXPERIMENTAL
//#include <glm/gtx/transform.hpp>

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
SceneManager::SceneManager(ShaderManager* pShaderManager)
{
	m_pShaderManager = pShaderManager;
	m_basicMeshes = new ShapeMeshes();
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
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		// if the loaded image is in RGB format
		if (colorChannels == 3)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
		// if the loaded image is in RGBA format - it supports transparency
		else if (colorChannels == 4)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
		else
		{
			std::cout << "Not implemented to handle image with " << colorChannels << " channels" << std::endl;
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
		glGenTextures(1, &m_textureIDs[i].ID);
	}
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
			material.diffuseColor = m_objectMaterials[index].diffuseColor;
			material.specularColor = m_objectMaterials[index].specularColor;
			material.shininess = m_objectMaterials[index].shininess;
		}
		else
		{
			index++;
		}
	}

	return(true);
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
	glm::vec3 positionXYZ)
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

	modelView = translation * rotationZ * rotationY * rotationX * scale;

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
void SceneManager::SetShaderTexture(
	std::string textureTag)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, true);

		int textureID = -1;
		textureID = FindTextureSlot(textureTag);
		m_pShaderManager->setSampler2DValue(g_TextureValueName, textureID);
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
			m_pShaderManager->setVec3Value("material.diffuseColor", material.diffuseColor);
			m_pShaderManager->setVec3Value("material.specularColor", material.specularColor);
			m_pShaderManager->setFloatValue("material.shininess", material.shininess);
		}
	}
}

/**************************************************************/
/*** STUDENTS CAN MODIFY the code in the methods BELOW for  ***/
/*** preparing and rendering their own 3D replicated scenes.***/
/*** Please refer to the code in the OpenGL sample project  ***/
/*** for assistance.                                        ***/
/**************************************************************/

 /***********************************************************
  *  DefineObjectMaterials()
  *
  *  This method is used for configuring the various material
  *  settings for all of the objects within the 3D scene.
  ***********************************************************/
void SceneManager::DefineObjectMaterials()
{

	// define odject materials
	OBJECT_MATERIAL goldMaterial;
	goldMaterial.diffuseColor = glm::vec3(0.3f, 0.3f, 0.2f);
	goldMaterial.specularColor = glm::vec3(0.6f, 0.5f, 0.4f);
	goldMaterial.shininess = 22.0;
	goldMaterial.tag = "gold";

	m_objectMaterials.push_back(goldMaterial);

	OBJECT_MATERIAL cementMaterial;
	cementMaterial.diffuseColor = glm::vec3(0.5f, 0.5f, 0.5f);
	cementMaterial.specularColor = glm::vec3(0.4f, 0.4f, 0.4f);
	cementMaterial.shininess = 0.5;
	cementMaterial.tag = "cement";
	m_objectMaterials.push_back(cementMaterial);

	OBJECT_MATERIAL woodMaterial;
	woodMaterial.diffuseColor = glm::vec3(0.3f, 0.2f, 0.1f);
	woodMaterial.specularColor = glm::vec3(0.1f, 0.1f, 0.1f);
	woodMaterial.shininess = 0.3;
	woodMaterial.tag = "wood";
	m_objectMaterials.push_back(woodMaterial);

	OBJECT_MATERIAL tileMaterial;
	tileMaterial.diffuseColor = glm::vec3(0.3f, 0.2f, 0.1f);
	tileMaterial.specularColor = glm::vec3(0.4f, 0.5f, 0.6f);
	tileMaterial.shininess = 25.0f;
	tileMaterial.tag = "tile";
	m_objectMaterials.push_back(tileMaterial);

	OBJECT_MATERIAL glassMaterial;
	glassMaterial.diffuseColor = glm::vec3(0.3f, 0.3f, 0.3f);
	glassMaterial.specularColor = glm::vec3(0.6f, 0.6f, 0.6f);
	glassMaterial.shininess = 85.0;
	glassMaterial.tag = "glass";
	m_objectMaterials.push_back(glassMaterial);

	OBJECT_MATERIAL clayMaterial;
	clayMaterial.diffuseColor = glm::vec3(0.4f, 0.4f, 0.5f);
	clayMaterial.specularColor = glm::vec3(0.2f, 0.2f, 0.4f);
	clayMaterial.shininess = 0.5;
	clayMaterial.tag = "clay";
	m_objectMaterials.push_back(clayMaterial);
}




/***********************************************************
 *  SetupSceneLights()
 *
 *  This method is called to add and configure the light
 *  sources for the 3D scene.  There are up to 4 light sources.
 ***********************************************************/
void SceneManager::SetupSceneLights()
{
	//turn on the first light source and set its properties
	m_pShaderManager->setBoolValue("bUseLighting", true);

	// daylight from the right
	m_pShaderManager->setBoolValue("directionalLight.bActive", true);// turn on the directional light source
	m_pShaderManager->setVec3Value("directionalLight.direction", -1.2f, -0.8f, -0.2f);// set the light direction for the directional light source
	m_pShaderManager->setVec3Value("directionalLight.ambient", 0.22f, 0.22f, 0.24f);// set the ambient light color to daylight
	m_pShaderManager->setVec3Value("directionalLight.diffuse", 0.55f, 0.58f, 0.62f);// set the diffuse light color to daylight
	m_pShaderManager->setVec3Value("directionalLight.specular", 0.35f, 0.35f, 0.38f);// set the specular light color to daylight



	// ambient from the left                     
	m_pShaderManager->setBoolValue("pointLights[0].bActive", true);// turn on the first point light source
	m_pShaderManager->setVec3Value("pointLights[0].position", -10.0f, 5.0f, 4.0f);// set the position of the first point light source
	m_pShaderManager->setVec3Value("pointLights[0].ambient", 0.16f, 0.14f, 0.13f);// set the ambient light color soft warm white
	m_pShaderManager->setVec3Value("pointLights[0].diffuse", 0.20f, 0.18f, 0.16f);// set the diffuse light color soft warm white	
	m_pShaderManager->setVec3Value("pointLights[0].specular", 0.10f, 0.10f, 0.10f);//set the specular light color soft warm white

	// turn off the other two point light sources
	m_pShaderManager->setBoolValue("pointLights[1].bActive", false);
	m_pShaderManager->setBoolValue("pointLights[2].bActive", false);
	m_pShaderManager->setBoolValue("pointLights[3].bActive", false);
	m_pShaderManager->setBoolValue("pointLights[4].bActive", false);


	// set the spotlight from above
	m_pShaderManager->setBoolValue("spotLight.bActive", true);//turn on the spotlight
	m_pShaderManager->setVec3Value("spotLight.position", 0.0f, 10.0f, -1.5f);// set the position of the spotlight
	m_pShaderManager->setVec3Value("spotLight.direction", 0.0f, -1.0f, 0.35f);// set the direction of the spotlight

	m_pShaderManager->setFloatValue("spotLight.cutOff", cos(glm::radians(20.0f)));// set the inner cutoff angle of the spotlight	
	m_pShaderManager->setFloatValue("spotLight.outerCutOff", cos(glm::radians(32.0f)));// set the outer cutoff angle of the spotlight	

	m_pShaderManager->setFloatValue("spotLight.constant", 1.0f);// set the constant attenuation factor of the spotlight
	m_pShaderManager->setFloatValue("spotLight.linear", 0.045f);// set the linear attenuation factor of the spotlight
	m_pShaderManager->setFloatValue("spotLight.quadratic", 0.0075f);// set the quadratic attenuation factor of the spotlight

	m_pShaderManager->setVec3Value("spotLight.ambient", 0.18f, 0.18f, 0.18f);// set the ambient light color of the spotlight
	m_pShaderManager->setVec3Value("spotLight.diffuse", 0.95f, 0.95f, 0.90f);// set the diffuse light color of the spotlight
	m_pShaderManager->setVec3Value("spotLight.specular", 0.80f, 0.80f, 0.80f);// set the specular light color of the spotlight

}

/***********************************************************
 *  PrepareScene()
 *
 *  This method is used for preparing the 3D scene by loading
 *  the shapes, textures in memory to support the 3D scene
 *  rendering
 ***********************************************************/
void SceneManager::PrepareScene()
{
	// define the materials for objects in the scene
	DefineObjectMaterials();
	// add and define the light sources for the scene
	SetupSceneLights();



	// only one instance of a particular mesh needs to be
	// loaded in memory no matter how many times it is drawn
	// in the rendered 3D scene

	m_basicMeshes->LoadPlaneMesh();
	m_basicMeshes->LoadBoxMesh();      // controller body, handles, D-pad, and center buttons
	m_basicMeshes->LoadSphereMesh();   // rounded sides of the controller
	m_basicMeshes->LoadCylinderMesh(); // analog sticks and controller buttons
	m_basicMeshes->LoadTorusMesh();     // analog stick bases and controller buttons
	m_basicMeshes->LoadConeMesh();      // screwdriver 

	CreateGLTexture("textures/black.jpg", "black");

	CreateGLTexture("textures/black4.jpg", "black4");
	CreateGLTexture("textures/black7.jpg", "black7");
	CreateGLTexture("textures/button.jpg", "button");
	CreateGLTexture("textures/button2.jpg", "directional");
	CreateGLTexture("textures/camo.jpg", "camo");
	CreateGLTexture("textures/blue.jpg", "table");
	CreateGLTexture("textures/bluerubber.jpg", "bluerubber");
	CreateGLTexture("textures/whiterubber.jpg", "whiterubber");
	CreateGLTexture("textures/stainless.jpg", "lid");

	CreateGLTexture("textures/dory.jpg", "shark");
	CreateGLTexture("textures/red.jpg", "cap");
	CreateGLTexture("textures/showblack.jpg", "shoeblack");
	CreateGLTexture("textures/showgray.jpg", "shoegray");
	CreateGLTexture("textures/shoetext.jpg", "shoetext");
	// Bind textures
	BindGLTextures();
}




/***********************************************************
 *  RenderScene()
 *
 *  This method is used for rendering the 3D scene by
 *  transforming and drawing the basic 3D shapes
 ***********************************************************/
void SceneManager::RenderScene()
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

	//****************************************************************
	//Ping Pong Table used as the Plane Mesh
	//****************************************************************

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(10.0f, 1.0f, 8.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, 0.0f, 1.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("table");
	SetShaderMaterial("tile");
	SetTextureUVScale(1.0f, 1.0f);

	// draw the mesh with transformation values
	m_basicMeshes->DrawPlaneMesh();

	// White center line on Ping Pong Table

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.05f, 0.01f, 14.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, 0.2f, 1.6f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(1, 1, 1, 1);

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();


	// Front/bottom border line

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(20.0f, 0.01f, 0.2f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, 0.01f, 8.9f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(1, 1, 1, 1);

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();


	// top  border line on Ping Pong Table 

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(20.0f, 0.01f, 0.2f),

		// set the XYZ rotation for the mesh
		XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, 0.01f, -7.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(1, 1, 1, 1);

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	// Left side border line on Ping Pong Table 

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.2f, 0.01f, 16.0f),

		// set the XYZ rotation for the mesh
		XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-9.9f, 0.01f, 1.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(1, 1, 1, 1);

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	// Right side border line on Ping Pong Table 

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.2f, 0.01f, 16.0f),

		// set the XYZ rotation for the mesh
		XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(9.9f, 0.01f, 1.f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(1, 1, 1, 1);

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	//****************************************************************
	//Game Controller 
	//****************************************************************
	
	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(2.4f, 0.28f, 1.3f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, 0.52f, 7.0f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("camo");
	SetShaderMaterial("glass");
	SetTextureUVScale(1.0f, 1.0f);

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	/****************************************************************/
	//Rounded Left side of the controller used as the Cylinder Mesh

// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.75f, 0.28f, 0.60f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-1.05f, 0.40f, 6.95f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);


	SetShaderTexture("camo");
	SetShaderMaterial("glass");
	SetTextureUVScale(1.0f, 1.0f);

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();


	/****************************************************************/
	//Rounded Right side of the controller used as the Cylinder Mesh

// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.75f, 0.28f, 0.60f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(1.05f, 0.40f, 6.95f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("camo");
	SetShaderMaterial("glass");
	SetTextureUVScale(1.0f, 1.0f);

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();





	/****************************************************************/
	//Left Controller Handle used as the Box Mesh

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.45f, 0.28f, 1.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-1.59f, 0.40f, 7.85f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("camo");
	SetShaderMaterial("glass");
	SetTextureUVScale(1.0f, 1.0f);

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();




	/****************************************************************/
	//Right Controller Handle used as the Box Mesh

// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.45f, 0.28f, 1.0f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(1.61f, 0.40f, 7.85f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);


	SetShaderTexture("camo");
	SetShaderMaterial("glass");
	SetTextureUVScale(1.0f, 1.0f);


	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();

	/****************************************************************/

//Left Controller inner Handle used as the Box Mesh

// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.28f, 0.28f, 1.00f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = -28.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-1.20f, 0.42f, 8.00f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("black4");
	SetShaderMaterial("glass");
	SetTextureUVScale(1.0f, 1.0f);

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();




	/****************************************************************/
	//Right Controller inner Handle used as the Box Mesh

// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.28f, 0.28f, 1.00f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 28.0f;
	ZrotationDegrees = 0.0f;


	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(1.20f, 0.42f, 8.00f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);


	SetShaderTexture("black4");
	SetShaderMaterial("glass");
	SetTextureUVScale(1.0f, 1.0f);


	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();



	/****************************************************************/
	//Controller Center lower Box Mesh

// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(1.75f, 0.39f, 0.69f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, 0.52f, 7.5f);


	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);


	SetShaderTexture("black4");
	SetShaderMaterial("glass");
	SetTextureUVScale(1.0f, 1.0f);

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	/****************************************************************/
// Left analog stick used as a cylinder mesh

// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.20f, 0.14f, 0.20f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-0.65f, 0.76f, 7.45f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("button");
	SetShaderMaterial("clay");
	SetTextureUVScale(1.0f, 1.0f);

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();



	/****************************************************************/
// Right analog stick used as a cylinder mesh


// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.20f, 0.14f, 0.20f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.65f, 0.76f, 7.45f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("button");
	SetShaderMaterial("clay");
	SetTextureUVScale(1.0f, 1.0f);

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();



	/****************************************************************/
//D-pad horizontal on Controller used as the Box Mesh

// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.55f, 0.07f, 0.18f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-1.20f, 0.80f, 6.90f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("black7");
	SetTextureUVScale(1.0f, 1.0f);

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();


	/****************************************************************/
	//D-pad vertical on Controller used as the Box Mesh

	// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(0.18f, 0.07f, 0.55f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(-1.20f, 0.80f, 6.90f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("black7");
	SetTextureUVScale(1.0f, 1.0f);

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();



	/****************************************************************/
	//Right Controller buttons used as the Cylinder Mesh

	// set the XYZ scale for the mesh

	scaleXYZ = glm::vec3(0.14f, 0.07f, 0.14f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	//bottom button
	positionXYZ = glm::vec3(1.28f, 0.70f, 7.20f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);


	SetShaderTexture("black7");
	SetShaderMaterial("glass");
	SetTextureUVScale(1.0f, 1.0f);

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();

	// set the XYZ position for the mesh
	//top button
	positionXYZ = glm::vec3(1.28f, 0.70f, 6.70f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("black7");
	SetShaderMaterial("glass");
	SetTextureUVScale(1.0f, 1.0f);

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();

	/****************************************************************/
	// set the XYZ position for the mesh
	//left button
	positionXYZ = glm::vec3(0.98f, 0.70f, 6.90f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("black7");
	SetShaderMaterial("glass");
	SetTextureUVScale(1.0f, 1.0f);

	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();


	// set the XYZ position for the mesh
	//right button
	positionXYZ = glm::vec3(1.58f, 0.70f, 6.90f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("black7");
	SetShaderMaterial("glass");
	SetTextureUVScale(1.0f, 1.0f);


	// draw the mesh with transformation values
	m_basicMeshes->DrawCylinderMesh();

	/****************************************************************/
	// Small Controller buttons used as the BOX Mesh

	// set the XYZ scale for the mesh

	scaleXYZ = glm::vec3(0.09f, 0.04f, 0.20f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 12.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	//left button
	positionXYZ = glm::vec3(-0.98f, 0.70f, 6.50f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("black");
	SetTextureUVScale(1.0f, 1.0f);


	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	// set the XYZ position for the mesh
	//right button

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = -12.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(0.98f, 0.70f, 6.50f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("black");
	SetTextureUVScale(1.0f, 1.0f);

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	// Center Controller Touchpad used as the BOX Mesh

	// set the XYZ scale for the mesh

	scaleXYZ = glm::vec3(0.04f, 0.03f, 1.10f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 12.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	//left side of touchpad
	positionXYZ = glm::vec3(-0.78f, 0.70f, 6.90f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("black");
	SetTextureUVScale(1.0f, 1.0f);


	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();

	// set the XYZ position for the mesh
	//right side of touchpad

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = -12.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(0.78f, 0.70f, 6.90f);

	// set the transformations into memory to be used on the drawn meshes
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("black");
	SetTextureUVScale(1.0f, 1.0f);

	// draw the mesh with transformation values
	m_basicMeshes->DrawBoxMesh();



	/****************************************************************/
	// Popcorn Can body using Cylinder Mesh
	//****************************************************************
	

// set the XYZ scale for the mesh
	scaleXYZ = glm::vec3(2.15f, 4.55f, 2.15f);

	// set the XYZ rotation for the mesh
	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// set the XYZ position for the mesh
	positionXYZ = glm::vec3(0.0f, 0.34f, 2.45f);

	// set the transformations into memory
	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("shark");
	SetShaderMaterial("glass");
	SetTextureUVScale(1.0f, 1.0f);

	// draw the mesh
	m_basicMeshes->DrawCylinderMesh();

	/****************************************************************/
// Can lid using Cylinder Mesh

	scaleXYZ = glm::vec3(2.18f, 0.15f, 2.18f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(0.0f, 4.8f, 2.45f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("lid");
	SetShaderMaterial("glass");
	SetTextureUVScale(1.0f, 1.0f);

	m_basicMeshes->DrawCylinderMesh();


	/****************************************************************/
	// Bottom rim of can using Cylinder Mesh

	scaleXYZ = glm::vec3(2.18f, 0.09f, 2.18f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(0.0f, 0.29f, 2.45f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("lid");
	SetShaderMaterial("glass");
	SetTextureUVScale(1.0f, 1.0f);


	m_basicMeshes->DrawCylinderMesh();

	//****************************************************************
	//Red hat dome using Sphere Mesh
	//****************************************************************

	scaleXYZ = glm::vec3(1.5f, 1.45f, 1.5f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// Move hat to left side of table
	positionXYZ = glm::vec3(-4.80f, 0.70f, 2.10f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("cap");
	SetShaderMaterial("clay");
	SetTextureUVScale(1.0f, 1.0f);



	m_basicMeshes->DrawSphereMesh();


	/****************************************************************/
	// Red hat brim using Cylinder Mesh

	// Flattened cylinder creates a realistic, rounded brim
	scaleXYZ = glm::vec3(1.4f, 0.01f, 1.4f);

	XrotationDegrees = 5.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	// Sits at the front base of the dome
	positionXYZ = glm::vec3(-4.80f, 0.35f, 2.90f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.85f, 0.02f, 0.02f, 1.0f);
	SetShaderTexture("cap");
	SetShaderMaterial("clay");
	SetTextureUVScale(1.0f, 1.0f);

	m_basicMeshes->DrawCylinderMesh();


	/****************************************************************/
	// top button on hat using Sphere Mesh

	scaleXYZ = glm::vec3(0.15f, 0.08f, 0.15f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-4.73f, 2.20f, 2.19f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.65f, 0.00f, 0.00f, 1.0f);

	
	m_basicMeshes->DrawSphereMesh();




	/****************************************************************/
	// Football
	/****************************************************************/

	
	// Football bkue side
	scaleXYZ = glm::vec3(1.68f, 0.75f, 0.76f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-4.9f, 0.76f, 7.7f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("bluerubber");
	SetTextureUVScale(1.0f, 2.0f);

	m_basicMeshes->DrawSphereMesh();
	

	// Football white side
   

	scaleXYZ = glm::vec3(1.68f, 0.75f, 0.76f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-4.9f, 0.76f, 7.5f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);
	SetShaderTexture("whiterubber");
	SetTextureUVScale(1.0f, 2.0f);
	
	m_basicMeshes->DrawSphereMesh();

	



	//Thin white center seam band
	scaleXYZ = glm::vec3(1.30f, 0.59f, 0.30f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-4.9f, 0.78f, 7.6f);  

	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	SetShaderColor(0.97f, 0.97f, 0.97f, 1.0f);
	m_basicMeshes->DrawTorusMesh();

	// Rough text panel

	scaleXYZ = glm::vec3(1.07f, 0.41f, 0.01f);

	XrotationDegrees = 58.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-4.9f, 1.45f, 7.21f);         
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	SetShaderColor(0.05f, 0.05f, 0.05f, 1.0f);           // black
	m_basicMeshes->DrawBoxMesh();   

	// horizontal lace line across the grips
	scaleXYZ = glm::vec3(1.10f, 0.63f, 0.06f);

	XrotationDegrees = 90.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;

	positionXYZ = glm::vec3(-4.9f, 0.83f, 7.50f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);
	SetShaderColor(0.97f, 0.97f, 0.97f, 1.0f);
	m_basicMeshes->DrawTorusMesh();


	// football grip/laces

	scaleXYZ = glm::vec3(0.08f, 0.08f, 0.09f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 90.0f;
	ZrotationDegrees = 0.0f;

	SetShaderColor(0.97f, 0.97f, 0.97f, 1.0f);

	positionXYZ = glm::vec3(-5.50f, 0.80f, 6.86f);
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	m_basicMeshes->DrawTorusMesh();

	positionXYZ = glm::vec3(-5.30f, 0.80f, 6.79f);
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	m_basicMeshes->DrawTorusMesh();

	positionXYZ = glm::vec3(-5.10f, 0.80f, 6.77f);
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	m_basicMeshes->DrawTorusMesh();

	positionXYZ = glm::vec3(-4.90f, 0.80f, 6.75f);
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	m_basicMeshes->DrawTorusMesh();

	positionXYZ = glm::vec3(-4.70f, 0.80f, 6.77f);
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	m_basicMeshes->DrawTorusMesh();

	positionXYZ = glm::vec3(-4.50f, 0.80f, 6.81f);
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	m_basicMeshes->DrawTorusMesh();

	positionXYZ = glm::vec3(-4.30f, 0.80f, 6.84f);
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	m_basicMeshes->DrawTorusMesh();

	positionXYZ = glm::vec3(-4.10f, 0.80f, 6.90f);
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	m_basicMeshes->DrawTorusMesh();


	//****************************************************************
    // sneaker / shoe
	//****************************************************************

	float shoeYRot = -28.0f;

	/****************************************************************/
	// White sole

	scaleXYZ = glm::vec3(2.35f, 0.18f, 0.85f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = shoeYRot;
	ZrotationDegrees = 0.0f;
	positionXYZ = glm::vec3(5.50f, 0.24f, 2.70f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.96f, 0.96f, 0.96f, 1.0f);
	SetShaderMaterial("cement");
	m_basicMeshes->DrawCylinderMesh();

	/****************************************************************/
	// Back / heel section

	scaleXYZ = glm::vec3(0.95f, 1.05f, 0.68f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = shoeYRot;
	ZrotationDegrees = 0.0f;
	positionXYZ = glm::vec3(4.26f, 0.43f, 1.99f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("shoegray");
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderMaterial("cement");
	m_basicMeshes->DrawCylinderMesh();

	/****************************************************************/
// Back top section

	scaleXYZ = glm::vec3(0.75f, 0.55f, 1.20f);
	XrotationDegrees = 90.0f;
	YrotationDegrees = shoeYRot;
	ZrotationDegrees = 0.0f;
	positionXYZ = glm::vec3(4.26f, 1.70f, 1.99f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("shoegray");
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderMaterial("cement");
	m_basicMeshes->DrawTorusMesh();


	


	/****************************************************************/
	// Main black 

	scaleXYZ = glm::vec3(1.15f, 0.82f, 1.35f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = shoeYRot;
	ZrotationDegrees = 0.0f;
	positionXYZ = glm::vec3(4.99f, 0.90f, 2.42f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("shoeblack");
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderMaterial("clay");
	m_basicMeshes->DrawBoxMesh();


	/****************************************************************/
	// Rounded toe area


	scaleXYZ = glm::vec3(1.17f, 0.18f, 0.75f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = shoeYRot;
	ZrotationDegrees = 0.0f;
	
	positionXYZ = glm::vec3(6.55f, 0.45f, 3.23f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("shoetext");
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderMaterial("cement");
	m_basicMeshes->DrawCylinderMesh();


	/****************************************************************/
	// BLACK toe overlay

	scaleXYZ = glm::vec3(1.17f, 0.18f, 0.75f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = shoeYRot;
	ZrotationDegrees = 0.0f;
	positionXYZ = glm::vec3(6.45f, 0.75f, 3.23f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("shoeblack");
	SetTextureUVScale(1.0f, 1.0f);;
	SetShaderMaterial("clay");
	m_basicMeshes->DrawSphereMesh();

	/****************************************************************/
	// Tongue


	scaleXYZ = glm::vec3(2.58f, 0.08f, 1.19f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = -26.0f;
	ZrotationDegrees = -35.0f;
	positionXYZ = glm::vec3(5.51f, 1.63f, 2.70f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("shoeblack");
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderMaterial("clay");
	m_basicMeshes->DrawBoxMesh();



	/****************************************************************/
	// side upper
	

	scaleXYZ = glm::vec3(0.86f, 0.85f, 1.04f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = shoeYRot;
	ZrotationDegrees = -31.0f;
	positionXYZ = glm::vec3(4.99f, 1.45f, 2.42f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("shoeblack");
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderMaterial("clay");
	m_basicMeshes->DrawBoxMesh();

	/****************************************************************/
// Side front round

	scaleXYZ = glm::vec3(0.72f, 0.41f, 0.90f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = shoeYRot;
	ZrotationDegrees = -20.0f;
	positionXYZ = glm::vec3(5.99f, 0.75f, 2.92f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("shoetext");
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderMaterial("cement");
	m_basicMeshes->DrawSphereMesh();

	

	/****************************************************************/
		// side
		

	scaleXYZ = glm::vec3(1.58f, 0.30f, 1.45f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = shoeYRot;
	ZrotationDegrees = 0.0f;
	positionXYZ = glm::vec3(5.97f, 0.50f, 2.92f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderTexture("shoetext");
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderMaterial("cement");
	m_basicMeshes->DrawBoxMesh();


	/****************************************************************/
	// White side stripe /swoosh substitute part 1

	scaleXYZ = glm::vec3(1.23f, 0.08f, 0.06f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = shoeYRot;
	ZrotationDegrees = -22.0f;
	positionXYZ = glm::vec3(3.84f, 1.10f, 2.55f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.97f, 0.97f, 0.97f, 1.0f);
	SetShaderMaterial("cement");
	m_basicMeshes->DrawBoxMesh();


	/****************************************************************/
	// White side stripe / swoosh substitute part 2

	scaleXYZ = glm::vec3(0.24f, 0.24f, 0.06f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = shoeYRot;
	ZrotationDegrees = -20.0f;
	positionXYZ = glm::vec3(4.35f, 1.02f, 2.89f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.97f, 0.97f, 0.97f, 1.0f);
	SetShaderMaterial("cement");
	m_basicMeshes->DrawSphereMesh();

	/****************************************************************/
	// White side stripe/ swoosh substitute part 3

	scaleXYZ = glm::vec3(0.14f, 0.14f, 0.06f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = shoeYRot;
	ZrotationDegrees = -20.0f;
	positionXYZ = glm::vec3(4.25f, 1.10f, 2.82f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);


	SetShaderTexture("shoeblack");
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderMaterial("cement");
	m_basicMeshes->DrawSphereMesh();


	/****************************************************************/
// lace loop side 

	scaleXYZ = glm::vec3(2.03f, 0.28f, 0.02f);
	//XrotationDegrees = 0.0f;
	YrotationDegrees = -26.0f;
	ZrotationDegrees = -35.0f;
	positionXYZ = glm::vec3(5.20f, 1.40f, 3.11f);
	

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);


	SetShaderTexture("shoegray");
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderMaterial("cement");
	m_basicMeshes->DrawBoxMesh();

	/****************************************************************/
// lace loop side 2

	scaleXYZ = glm::vec3(2.03f, 0.28f, 0.02f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = -26.0f;
	ZrotationDegrees = -35.0f;
	positionXYZ = glm::vec3(5.65f, 1.36f, 2.11f);


	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);


	SetShaderTexture("shoegray");
	SetTextureUVScale(1.0f, 1.0f);
	m_basicMeshes->DrawBoxMesh();

	
/****************************************************************/
// Shoe laces 
// lace 1 is closest to the top

	scaleXYZ = glm::vec3(0.30f, 0.05f, 0.95f);
	XrotationDegrees = -12.0f;
	YrotationDegrees = shoeYRot;
	ZrotationDegrees = 0.0f;

	// lace 1 - closest to the top 
	positionXYZ = glm::vec3(5.25f, 2.00f, 2.50f);
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	SetShaderColor(0.02f, 0.02f, 0.02f, 1.0f);
	SetShaderMaterial("clay");
	m_basicMeshes->DrawBoxMesh();

	// lace 2 - slightly lower
	positionXYZ = glm::vec3(5.49f, 1.79f, 2.66f);
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	SetShaderColor(0.02f, 0.02f, 0.02f, 1.0f);
	SetShaderMaterial("clay");
	m_basicMeshes->DrawBoxMesh();

	// lace 3 - lower
	positionXYZ = glm::vec3(5.73f, 1.58f, 2.82f);
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	SetShaderColor(0.02f, 0.02f, 0.02f, 1.0f);
	SetShaderMaterial("clay");
	m_basicMeshes->DrawBoxMesh();

	// lace 4 - lower
	positionXYZ = glm::vec3(5.97f, 1.37f, 2.98f);
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	SetShaderColor(0.02f, 0.02f, 0.02f, 1.0f);
	SetShaderMaterial("clay");
	m_basicMeshes->DrawBoxMesh();

	// lace 5 - lowest / closest to toe
	positionXYZ = glm::vec3(6.21f, 1.16f, 3.f);
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	SetShaderColor(0.02f, 0.02f, 0.02f, 1.0f);
	SetShaderMaterial("clay");
	m_basicMeshes->DrawBoxMesh();


	
	/****************************************************************/
	// lace loop side  6 tholes


	scaleXYZ = glm::vec3(0.06f, 0.06f, 0.03f);
	XrotationDegrees = 0.0f;
	YrotationDegrees = -26.0f;
	ZrotationDegrees = -18.0f;
	SetShaderColor(0.03f, 0.03f, 0.03f, 1.0f);
	SetShaderMaterial("clay");;

	// eyelet 1 
	positionXYZ = glm::vec3(4.28f, 1.88f, 2.77f);
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	m_basicMeshes->DrawSphereMesh();

	// eyelet 2 
	positionXYZ = glm::vec3(4.66f, 1.78f, 2.80f);
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	m_basicMeshes->DrawSphereMesh();

	// eyelet 3 
	positionXYZ = glm::vec3(5.04f, 1.58f, 3.00f);
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	m_basicMeshes->DrawSphereMesh();

	// eyelet 4 
	positionXYZ = glm::vec3(5.42f, 1.35f, 3.32f);
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	m_basicMeshes->DrawSphereMesh();

	// eyelet 5 
	positionXYZ = glm::vec3(5.60f, 1.20f, 3.69f);
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	m_basicMeshes->DrawSphereMesh();

	// eyelet 6 
	positionXYZ = glm::vec3(5.98f, 0.98f, 3.70f);
	SetTransformations(scaleXYZ, XrotationDegrees, YrotationDegrees, ZrotationDegrees, positionXYZ);
	m_basicMeshes->DrawSphereMesh();

	


	//****************************************************************/
	// Screwdriver  
	//****************************************************************


	// Handle - black cylinder

	scaleXYZ = glm::vec3(0.16f, 1.10f, 0.16f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 90.0f;

	positionXYZ = glm::vec3(-4.85f, 0.18f, 4.70f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.05f, 0.05f, 0.05f, 1.0f);
	SetShaderMaterial("clay");

	m_basicMeshes->DrawCylinderMesh();

	/****************************************************************/
	// Handle accent band 

	scaleXYZ = glm::vec3(0.17f, 0.10f, 0.17f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 90.0f;

	positionXYZ = glm::vec3(-4.85f, 0.18f, 4.70f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.95f, 0.80f, 0.10f, 1.0f);
	SetShaderMaterial("clay");

	m_basicMeshes->DrawCylinderMesh();

	/****************************************************************/
	// Ferrule 

	scaleXYZ = glm::vec3(0.09f, 0.12f, 0.09f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 90.0f;

	positionXYZ = glm::vec3(-5.89f, 0.18f, 4.70f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.85f, 0.02f, 0.02f, 1.0f);
	SetShaderMaterial("gold");

	m_basicMeshes->DrawCylinderMesh();

	/****************************************************************/
	// Shaft 

	scaleXYZ = glm::vec3(0.04f, 1.15f, 0.04f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 90.0f;

	positionXYZ = glm::vec3(-5.98f, 0.18f, 4.70f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.75f, 0.75f, 0.78f, 1.0f);
	SetShaderMaterial("gold");

	m_basicMeshes->DrawCylinderMesh();

	/****************************************************************/
	// Tip 

	scaleXYZ = glm::vec3(0.05f, 0.05f, 0.03f);

	XrotationDegrees = 0.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 90.0f;

	positionXYZ = glm::vec3(-7.14f, 0.18f, 4.70f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	SetShaderColor(0.80f, 0.80f, 0.82f, 1.0f);
	SetShaderMaterial("gold");

	m_basicMeshes->DrawConeMesh();
}

//
//  main.cpp
//  OpenGL Advances Lighting
//
//  Created by CGIS on 28/11/16.
//  Copyright   2016 CGIS. All rights reserved.
//

#if defined (__APPLE__)
#define GLFW_INCLUDE_GLCOREARB
#define GL_SILENCE_DEPRECATION
#else
#define GLEW_STATIC
#include <GL/glew.h>
#endif

#include <GLFW/glfw3.h>
#include <cmath>
#include <glm/gtc/constants.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/matrix_inverse.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "SkyBox.hpp"
#include "Shader.hpp"
#include "Model3D.hpp"
#include "Camera.hpp"

#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>
#include <algorithm> 

int glWindowWidth = 1920;
int glWindowHeight = 1080;
int retina_width, retina_height;
GLFWwindow* glWindow = NULL;

const unsigned int SHADOW_WIDTH = 2048;
const unsigned int SHADOW_HEIGHT = 2048;

glm::mat4 model;
GLuint modelLoc;
glm::mat4 view;
GLuint viewLoc;
glm::mat4 projection;
GLuint projectionLoc;
glm::mat3 normalMatrix;
GLuint normalMatrixLoc;
glm::mat4 lightRotation;

glm::vec3 lightDir;
GLuint lightDirLoc;
glm::vec3 lightColor;
GLuint lightColorLoc;

glm::vec3 lampPosWorld;
GLuint lampPosLoc;


gps::Camera myCamera(
	glm::vec3(0.0f, 2.0f, 5.5f),
	glm::vec3(0.0f, 0.0f, 0.0f),
	glm::vec3(0.0f, 1.0f, 0.0f));
float cameraSpeed = 0.2f;

bool pressedKeys[1024];
float angleY = 0.0f;
GLfloat lightAngle;

gps::Model3D nanosuit;
gps::Model3D ground;
gps::Model3D lightCube;
gps::Model3D screenQuad;

gps::Shader myCustomShader;
gps::Shader lightShader;
gps::Shader screenQuadShader;
gps::Shader depthMapShader;

GLuint shadowMapFBO;
GLuint depthMapTexture;

bool showDepthMap;

gps::SkyBox mySkyBox;
gps::Shader skyboxShader;

gps::Model3D proiect;
gps::Model3D ball;

bool nightMode = false;
GLuint nightModeLoc = 0;


//BALL BOUNCE
glm::vec3 ballPosScene(0.0f, 0.8f, 0.0f); // x,z unde vrei; y deasupra solului
float ballVelY = 0.0f;
float ballGravity = -9.8f;
float ballRestitution = 0.8f;  
float ballRadius = 0.25f;      
float ballScale = 0.5f;       
bool ballEnabled = true;
// =

//  LAMP (felinar
glm::vec3 lampPosScene(-3.0343f, -2.9805f, 0.00057f); // coord din Blender 
GLuint lampPosEyeLoc = 0;
GLuint lampColorLoc = 0;
GLuint lampIntensityLoc = 0;
bool lampEnabled = true;
GLuint lampEnabledLoc = 0;
// ==========================


//CINEMATIC INTRO 
bool cinematicActive = true;
float cinematicTime = 0.0f;
const float CINEMATIC_DURATION = 7.0f;

glm::vec3 camStartPos(0.0f, 6.0f, 18.0f);
glm::vec3 camEndPos(0.0f, 2.0f, 5.5f);
glm::vec3 camLookAt(0.0f, -1.5f, 0.0f);

float cinematicPrevYaw = -90.0f;
float cinematicPrevPitch = 0.0f;
bool cinematicFirstFrame = true;

bool cinematicPitchInitialized = false;


// ==


//modes
int renderMode = 0;
// 0 = solid
// 1 = wireframe
// 2 = poligonal (flat)
// 3 = smooth
//end modes

// RAIN 
struct RainDrop {
	glm::vec3 pos;
	float speed;
};

std::vector<RainDrop> rain;
std::vector<glm::vec3> rainLineVerts; // 2 vertecsi per drop

int RAIN_COUNT = 2500;
float rainArea = 30.0f;
float rainTopY = 20.0f;
float rainBottomY = -2.0f;
float rainLength = 0.35f;

GLuint rainVAO = 0, rainVBO = 0;
gps::Shader rainShader;

bool showRain = true; // pornit by default
float lastFrame = 0.0f;
// ===========================================


//FOG
bool fogEnabled = false;
float fogDensity = 0.05f;
glm::vec3 fogColor(0.5f, 0.5f, 0.5f);
// ==========================================

// COLLISIONS 
float groundY = 0.0f;
float minX = -14.15f, maxX = 14.15f;
float minZ = -7.25f, maxZ = 7.25f;
float cameraHeight = 0.7f;

glm::vec3 planeCenter(0.0f, 0.0f, 0.0f);

// MINGEAAAAAAAAAAAAAAAA
void updateBall(float dt) {
	if (!ballEnabled) return;

	// gravitate + integrare
	ballVelY += ballGravity * dt;
	ballPosScene.y += ballVelY * dt;

	// bounce pe ground 
	float minY = groundY + ballRadius;

	if (ballPosScene.y < minY) {
		ballPosScene.y = minY;
		ballVelY = -ballVelY * ballRestitution;

		if (fabs(ballVelY) < 0.15f) {
			ballVelY = 4.5f; 
		}
	}

	if (ballPosScene.x < planeCenter.x + minX) ballPosScene.x = planeCenter.x + minX;
	if (ballPosScene.x > planeCenter.x + maxX) ballPosScene.x = planeCenter.x + maxX;
	if (ballPosScene.z < planeCenter.z + minZ) ballPosScene.z = planeCenter.z + minZ;
	if (ballPosScene.z > planeCenter.z + maxZ) ballPosScene.z = planeCenter.z + maxZ;
}





//COLLISION HELPERS
static glm::mat4 getSceneModelMatrix()
{
	glm::mat4 m(1.0f);
	m = glm::translate(m, glm::vec3(0.0f, -1.0f, 0.0f));
	m = glm::scale(m, glm::vec3(0.5f));
	return m;
}

static void clampCameraToGroundAndBounds()
{
	glm::vec3 camWorld = myCamera.getCameraPosition();

	glm::mat4 invScene = glm::inverse(getSceneModelMatrix());
	glm::vec3 camScene = glm::vec3(invScene * glm::vec4(camWorld, 1.0f));

	float cx = planeCenter.x;
	float cz = planeCenter.z;

	// sol + inaltime camera
	float minY = groundY + cameraHeight;
	if (camScene.y < minY) camScene.y = minY;

	// limite X/Z (in jurul centrului planului)
	if (camScene.x < cx + minX) camScene.x = cx + minX;
	if (camScene.x > cx + maxX) camScene.x = cx + maxX;
	if (camScene.z < cz + minZ) camScene.z = cz + minZ;
	if (camScene.z > cz + maxZ) camScene.z = cz + maxZ;

	// inapoi in world
	glm::vec3 camWorldClamped = glm::vec3(getSceneModelMatrix() * glm::vec4(camScene, 1.0f));
	myCamera.setPosition(camWorldClamped);
}
// ============================


GLenum glCheckError_(const char* file, int line) {
	GLenum errorCode;
	while ((errorCode = glGetError()) != GL_NO_ERROR)
	{
		std::string error;
		switch (errorCode)
		{
		case GL_INVALID_ENUM:                  error = "INVALID_ENUM"; break;
		case GL_INVALID_VALUE:                 error = "INVALID_VALUE"; break;
		case GL_INVALID_OPERATION:             error = "INVALID_OPERATION"; break;
		case GL_OUT_OF_MEMORY:                 error = "OUT_OF_MEMORY"; break;
		case GL_INVALID_FRAMEBUFFER_OPERATION: error = "INVALID_FRAMEBUFFER_OPERATION"; break;
		}
		std::cout << error << " | " << file << " (" << line << ")" << std::endl;
	}
	return errorCode;
}
#define glCheckError() glCheckError_(__FILE__, __LINE__)

// RAIN HELPERS
float frand(float a, float b) {
	return a + (b - a) * (rand() / (float)RAND_MAX);
}

void initRain(const glm::vec3& center) {
	rain.clear();
	rain.reserve(RAIN_COUNT);

	for (int i = 0; i < RAIN_COUNT; i++) {
		RainDrop d;
		d.pos.x = center.x + frand(-rainArea, rainArea);
		d.pos.z = center.z + frand(-rainArea, rainArea);
		d.pos.y = center.y + frand(0.0f, rainTopY);
		d.speed = frand(12.0f, 28.0f);
		rain.push_back(d);
	}

	rainLineVerts.resize(RAIN_COUNT * 2);
}

void setupRainBuffers() {
	glGenVertexArrays(1, &rainVAO);
	glGenBuffers(1, &rainVBO);

	glBindVertexArray(rainVAO);
	glBindBuffer(GL_ARRAY_BUFFER, rainVBO);

	glBufferData(GL_ARRAY_BUFFER,
		(GLsizeiptr)rainLineVerts.size() * sizeof(glm::vec3),
		nullptr,
		GL_DYNAMIC_DRAW);

	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
	glEnableVertexAttribArray(0);

	glBindVertexArray(0);
}

void updateRain(float dt, const glm::vec3& center) {
	for (auto& d : rain) {
		d.pos.y -= d.speed * dt;

		// un pic de vant (optional)
		d.pos.x += 0.6f * dt;
		d.pos.z += 0.25f * dt;

		if (d.pos.y < rainBottomY) {
			d.pos.x = center.x + frand(-rainArea, rainArea);
			d.pos.z = center.z + frand(-rainArea, rainArea);
			d.pos.y = center.y + rainTopY;
			d.speed = frand(12.0f, 28.0f);
		}
	}
}

void uploadRainLines() {
	for (int i = 0; i < RAIN_COUNT; i++) {
		glm::vec3 head = rain[i].pos;
		glm::vec3 tail = head + glm::vec3(0.0f, -rainLength, 0.0f);

		rainLineVerts[i * 2 + 0] = head;
		rainLineVerts[i * 2 + 1] = tail;
	}

	glBindBuffer(GL_ARRAY_BUFFER, rainVBO);
	glBufferSubData(GL_ARRAY_BUFFER, 0,
		(GLsizeiptr)rainLineVerts.size() * sizeof(glm::vec3),
		rainLineVerts.data());
}
// =

float smoothStep(float t) {
	if (t < 0.0f) t = 0.0f;
	if (t > 1.0f) t = 1.0f;
	return t * t * t * (t * (t * 6.0f - 15.0f) + 10.0f);
}

void updateCinematicCamera(float deltaTime) {
	if (!cinematicActive)
		return;

	cinematicTime += deltaTime;
	float t = cinematicTime / CINEMATIC_DURATION;
	if (t > 1.0f) t = 1.0f;

	// smooth cinematic timing
	float s = smoothStep(t);

	// un cerc complet (360°)
	float angle = s * glm::two_pi<float>();

	// raza si inaltimea cercului
	const float radius = 18.0f;
	const float startY = 14.0f;
	const float endY = 5.0f;

	glm::vec3 pos;
	pos.x = camLookAt.x + cos(angle) * radius;
	pos.z = camLookAt.z + sin(angle) * radius;
	pos.y = glm::mix(startY, endY, s);

	myCamera.setPosition(pos);

	// ORIENTARE
	glm::vec3 dir = glm::normalize(camLookAt - pos);

	float yawAbs = glm::degrees(atan2(dir.z, dir.x));
	float pitchAbs = glm::degrees(asin(dir.y)) - 30.0f; // priveste in jos

	if (pitchAbs < -89.0f) pitchAbs = -89.0f;
	if (pitchAbs > 89.0f) pitchAbs = 89.0f;

	
	if (cinematicFirstFrame) {
		myCamera.rotate(pitchAbs, yawAbs + 90.0f);
		cinematicPrevYaw = yawAbs;
		cinematicPrevPitch = pitchAbs;
		cinematicFirstFrame = false;
		return;
	}

	// delte pentru camera ta (care foloseste rotate incremental)
	float yawDelta = yawAbs - cinematicPrevYaw;
	float pitchDelta = pitchAbs - cinematicPrevPitch;

	if (yawDelta > 180.0f) yawDelta -= 360.0f;
	if (yawDelta < -180.0f) yawDelta += 360.0f;

	myCamera.rotate(pitchDelta, yawDelta);

	cinematicPrevYaw = yawAbs;
	cinematicPrevPitch = pitchAbs;

	// final cinematic
	if (t >= 1.0f) {
		cinematicActive = false;
		myCamera.setPosition(camEndPos);
		cinematicFirstFrame = true;
	}
}



void windowResizeCallback(GLFWwindow* window, int width, int height) {
	fprintf(stdout, "window resized to width: %d , and height: %d\n", width, height);
	//TODO
}

void keyboardCallback(GLFWwindow* window, int key, int scancode, int action, int mode) {
	if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
		glfwSetWindowShouldClose(window, GL_TRUE);

	// toggle depth map on N
	if (key == GLFW_KEY_N && action == GLFW_PRESS)
		showDepthMap = !showDepthMap;

	// toggle rain on M
	if (key == GLFW_KEY_M && action == GLFW_PRESS)
		showRain = !showRain;

	// toggle fog on F
	if (key == GLFW_KEY_F && action == GLFW_PRESS)
		fogEnabled = !fogEnabled;

	// toggle lamp on H
	if (key == GLFW_KEY_H && action == GLFW_PRESS)
		lampEnabled = !lampEnabled;

	if (key == GLFW_KEY_T && action == GLFW_PRESS)
		nightMode = !nightMode;



	//cresti/scazi densitatea cu +/-
	if (key == GLFW_KEY_KP_ADD && action == GLFW_PRESS)  fogDensity += 0.01f;
	if (key == GLFW_KEY_KP_SUBTRACT && action == GLFW_PRESS) fogDensity = std::max(0.0f, fogDensity - 0.01f);

	if (key >= 0 && key < 1024)
	{
		if (action == GLFW_PRESS)
			pressedKeys[key] = true;
		else if (action == GLFW_RELEASE)
			pressedKeys[key] = false;
	}

	//modes
	if (key == GLFW_KEY_1 && action == GLFW_PRESS) renderMode = 0;
	if (key == GLFW_KEY_2 && action == GLFW_PRESS) renderMode = 1;
	if (key == GLFW_KEY_3 && action == GLFW_PRESS) renderMode = 2;
	if (key == GLFW_KEY_4 && action == GLFW_PRESS) renderMode = 3;
}

void mouseCallback(GLFWwindow* window, double xpos, double ypos) {
	if (cinematicActive)
		return;
	static bool firstMouse = true;
	static float lastX = (float)glWindowWidth / 2.0f;
	static float lastY = (float)glWindowHeight / 2.0f;

	if (firstMouse) {
		lastX = (float)xpos;
		lastY = (float)ypos;
		firstMouse = false;
	}

	float xoffset = (float)xpos - lastX;
	float yoffset = lastY - (float)ypos;

	lastX = (float)xpos;
	lastY = (float)ypos;

	float sensitivity = 0.2f;
	xoffset *= sensitivity;
	yoffset *= sensitivity;

	myCamera.rotate(yoffset, xoffset);
}

void processMovement()
{
	if (cinematicActive)
		return;
	if (pressedKeys[GLFW_KEY_Q]) angleY -= 1.0f;
	if (pressedKeys[GLFW_KEY_E]) angleY += 1.0f;
	if (pressedKeys[GLFW_KEY_J]) lightAngle -= 1.0f;
	if (pressedKeys[GLFW_KEY_L]) lightAngle += 1.0f;

	if (pressedKeys[GLFW_KEY_W]) myCamera.move(gps::MOVE_FORWARD, cameraSpeed);
	if (pressedKeys[GLFW_KEY_S]) myCamera.move(gps::MOVE_BACKWARD, cameraSpeed);
	if (pressedKeys[GLFW_KEY_A]) myCamera.move(gps::MOVE_LEFT, cameraSpeed);
	if (pressedKeys[GLFW_KEY_D]) myCamera.move(gps::MOVE_RIGHT, cameraSpeed);
}

bool initOpenGLWindow()
{
	if (!glfwInit()) {
		fprintf(stderr, "ERROR: could not start GLFW3\n");
		return false;
	}

	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 1);
	glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

	//window scaling for HiDPI displays
	glfwWindowHint(GLFW_SCALE_TO_MONITOR, GLFW_TRUE);

	//for sRBG framebuffer
	glfwWindowHint(GLFW_SRGB_CAPABLE, GLFW_TRUE);

	//for antialising
	glfwWindowHint(GLFW_SAMPLES, 4);

	glWindow = glfwCreateWindow(glWindowWidth, glWindowHeight, "OpenGL Shader Example", NULL, NULL);
	if (!glWindow) {
		fprintf(stderr, "ERROR: could not open window with GLFW3\n");
		glfwTerminate();
		return false;
	}

	glfwSetWindowSizeCallback(glWindow, windowResizeCallback);
	glfwSetKeyCallback(glWindow, keyboardCallback);
	glfwSetCursorPosCallback(glWindow, mouseCallback);
	glfwSetInputMode(glWindow, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

	glfwMakeContextCurrent(glWindow);
	glfwSwapInterval(1);

#if not defined (__APPLE__)
	// start GLEW extension handler
	glewExperimental = GL_TRUE;
	glewInit();
#endif

	// get version info
	const GLubyte* renderer = glGetString(GL_RENDERER);
	const GLubyte* version = glGetString(GL_VERSION);
	printf("Renderer: %s\n", renderer);
	printf("OpenGL version supported %s\n", version);

	//for RETINA display
	glfwGetFramebufferSize(glWindow, &retina_width, &retina_height);

	return true;
}

void initOpenGLState()
{
	glClearColor(0.3f, 0.3f, 0.3f, 1.0f);
	glViewport(0, 0, retina_width, retina_height);

	glEnable(GL_DEPTH_TEST);
	glDepthFunc(GL_LESS);
	glEnable(GL_CULL_FACE);
	glCullFace(GL_BACK);
	glFrontFace(GL_CCW);

	glEnable(GL_FRAMEBUFFER_SRGB);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void initObjects() {
	proiect.LoadModel("objects/proiect_ok_blender/scena/proiect4.obj");
	lightCube.LoadModel("objects/cube/cube.obj");
	screenQuad.LoadModel("objects/quad/quad.obj");
	ball.LoadModel("objects/proiect_ok_blender/minge.obj"); 


	std::vector<const GLchar*> faces;
	faces.push_back("skybox/right.tga");
	faces.push_back("skybox/left.tga");
	faces.push_back("skybox/top.tga");
	faces.push_back("skybox/bottom.tga");
	faces.push_back("skybox/back.tga");
	faces.push_back("skybox/front.tga");
	mySkyBox.Load(faces);
}

void initShaders() {
	myCustomShader.loadShader("shaders/shaderStart.vert", "shaders/shaderStart.frag");
	myCustomShader.useShaderProgram();
	lightShader.loadShader("shaders/lightCube.vert", "shaders/lightCube.frag");
	lightShader.useShaderProgram();
	screenQuadShader.loadShader("shaders/screenQuad.vert", "shaders/screenQuad.frag");
	screenQuadShader.useShaderProgram();
	depthMapShader.loadShader("shaders/depthMap.vert", "shaders/depthMap.frag");
	depthMapShader.useShaderProgram();
	skyboxShader.loadShader("shaders/skyboxShader.vert", "shaders/skyboxShader.frag");
	skyboxShader.useShaderProgram();

	rainShader.loadShader("shaders/rain.vert", "shaders/rain.frag");
	rainShader.useShaderProgram();
}

void initUniforms() {
	myCustomShader.useShaderProgram();

	model = glm::mat4(1.0f);
	modelLoc = glGetUniformLocation(myCustomShader.shaderProgram, "model");
	glUniformMatrix4fv(modelLoc, 1, GL_FALSE, glm::value_ptr(model));

	view = myCamera.getViewMatrix();
	viewLoc = glGetUniformLocation(myCustomShader.shaderProgram, "view");
	glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

	// LAMP UNIFORMS 
	lampPosEyeLoc = glGetUniformLocation(myCustomShader.shaderProgram, "lampPosEye");
	lampColorLoc = glGetUniformLocation(myCustomShader.shaderProgram, "lampColor");
	lampIntensityLoc = glGetUniformLocation(myCustomShader.shaderProgram, "lampIntensity");

	lampEnabledLoc = glGetUniformLocation(myCustomShader.shaderProgram, "lampEnabled");
	glUniform1i(lampEnabledLoc, lampEnabled ? 1 : 0);


	glUniform3f(lampColorLoc, 1.0f, 0.95f, 0.8f);  
	glUniform1f(lampIntensityLoc, 2.0f);           
	// =

	nightModeLoc = glGetUniformLocation(myCustomShader.shaderProgram, "nightMode");


	normalMatrix = glm::mat3(glm::inverseTranspose(view * model));
	normalMatrixLoc = glGetUniformLocation(myCustomShader.shaderProgram, "normalMatrix");
	glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrix));

	projection = glm::perspective(glm::radians(45.0f), (float)retina_width / (float)retina_height, 0.1f, 1000.0f);
	projectionLoc = glGetUniformLocation(myCustomShader.shaderProgram, "projection");
	glUniformMatrix4fv(projectionLoc, 1, GL_FALSE, glm::value_ptr(projection));

	lightDir = glm::vec3(0.0f, 1.0f, 1.0f);
	lightRotation = glm::rotate(glm::mat4(1.0f), glm::radians(lightAngle), glm::vec3(0.0f, 1.0f, 0.0f));
	lightDirLoc = glGetUniformLocation(myCustomShader.shaderProgram, "lightDir");
	glUniform3fv(lightDirLoc, 1, glm::value_ptr(glm::inverseTranspose(glm::mat3(view * lightRotation)) * lightDir));

	lightColor = glm::vec3(1.0f, 1.0f, 1.0f);
	lightColorLoc = glGetUniformLocation(myCustomShader.shaderProgram, "lightColor");
	glUniform3fv(lightColorLoc, 1, glm::value_ptr(lightColor));

	lightShader.useShaderProgram();
	glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
}

void initFBO() {
	glGenFramebuffers(1, &shadowMapFBO);

	glGenTextures(1, &depthMapTexture);
	glBindTexture(GL_TEXTURE_2D, depthMapTexture);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, SHADOW_WIDTH, SHADOW_HEIGHT, 0, GL_DEPTH_COMPONENT, GL_FLOAT, NULL);

	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

	float borderColor[] = { 1.0f, 1.0f, 1.0f, 1.0f };
	glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

	glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, depthMapTexture, 0);

	glDrawBuffer(GL_NONE);
	glReadBuffer(GL_NONE);

	glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

glm::mat4 computeLightSpaceTrMatrix() {
	glm::vec3 lightPos = glm::mat3(lightRotation) * lightDir;
	glm::mat4 lightView = glm::lookAt(lightPos,
		glm::vec3(0.0f),
		glm::vec3(0.0f, 1.0f, 0.0f));
	const GLfloat near_plane = 0.1f, far_plane = 20.0f;
	glm::mat4 lightProjection = glm::ortho(-10.0f, 10.0f, -10.0f, 10.0f, near_plane, far_plane);
	return lightProjection * lightView;
}

void drawObjects(gps::Shader shader, bool depthPass) {

	shader.useShaderProgram();

	model = glm::rotate(glm::mat4(1.0f), glm::radians(angleY), glm::vec3(0.0f, 1.0f, 0.0f));
	glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));

	if (!depthPass) {
		normalMatrix = glm::mat3(glm::inverseTranspose(view * model));
		glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrix));
	}

	model = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, -1.0f, 0.0f));
	model = glm::scale(model, glm::vec3(0.5f));
	glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));

	if (!depthPass) {
		normalMatrix = glm::mat3(glm::inverseTranspose(view * model));
		glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(normalMatrix));
	}

	proiect.Draw(shader);
	//draw BALL
	if (ballEnabled) {
		glm::mat4 ballModel = getSceneModelMatrix();            // aceeasi baza ca scena
		ballModel = glm::translate(ballModel, ballPosScene);    // pozitie in scene space
		ballModel = glm::scale(ballModel, glm::vec3(ballScale));// marime

		glUniformMatrix4fv(glGetUniformLocation(shader.shaderProgram, "model"),
			1, GL_FALSE, glm::value_ptr(ballModel));

		if (!depthPass) {
			glm::mat3 ballNormalMatrix = glm::mat3(glm::inverseTranspose(view * ballModel));
			glUniformMatrix3fv(normalMatrixLoc, 1, GL_FALSE, glm::value_ptr(ballNormalMatrix));
		}

		ball.Draw(shader);
	}

}

void renderScene() {

	depthMapShader.useShaderProgram();
	glm::mat4 lightSpaceMatrix = computeLightSpaceTrMatrix();
	glUniformMatrix4fv(glGetUniformLocation(depthMapShader.shaderProgram, "lightSpaceTrMatrix"), 1, GL_FALSE, glm::value_ptr(lightSpaceMatrix));
	glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
	glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
	glClear(GL_DEPTH_BUFFER_BIT);
	drawObjects(depthMapShader, true);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);

	if (showDepthMap) {
		glViewport(0, 0, retina_width, retina_height);

		glClear(GL_COLOR_BUFFER_BIT);

		screenQuadShader.useShaderProgram();

		glActiveTexture(GL_TEXTURE0);
		glBindTexture(GL_TEXTURE_2D, depthMapTexture);
		glUniform1i(glGetUniformLocation(screenQuadShader.shaderProgram, "depthMap"), 0);

		glDisable(GL_DEPTH_TEST);
		screenQuad.Draw(screenQuadShader);
		glEnable(GL_DEPTH_TEST);
	}
	else {
		glViewport(0, 0, retina_width, retina_height);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

		if (renderMode == 1) {
			glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
		}
		else if (renderMode == 2) {
			glPolygonMode(GL_FRONT_AND_BACK, GL_POINT);
			glPointSize(3.0f);
			glEnable(GL_PROGRAM_POINT_SIZE);
		}
		else {
			glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		}

		myCustomShader.useShaderProgram();

		// view
		view = myCamera.getViewMatrix();
		glUniformMatrix4fv(viewLoc, 1, GL_FALSE, glm::value_ptr(view));

		//NIGHT MODE (ADDED)
		glUniform1i(nightModeLoc, nightMode ? 1 : 0);

		if (nightMode) {
			glUniform3f(lightColorLoc, 0.15f, 0.18f, 0.28f); // rece, slab
		}
		else {
			glUniform3f(lightColorLoc, 1.0f, 1.0f, 1.0f);    // zi
		}
		

		// fog
		glUniform1i(glGetUniformLocation(myCustomShader.shaderProgram, "fogEnabled"), fogEnabled ? 1 : 0);

		if (nightMode) {
			float nightFogDensity = 0.07f;
			glm::vec3 nightFogColor(0.08f, 0.10f, 0.14f);
			glUniform1f(glGetUniformLocation(myCustomShader.shaderProgram, "fogDensity"), nightFogDensity);
			glUniform3fv(glGetUniformLocation(myCustomShader.shaderProgram, "fogColor"), 1, glm::value_ptr(nightFogColor));

			// lampEnabled = true;
		}
		else {
			glUniform1f(glGetUniformLocation(myCustomShader.shaderProgram, "fogDensity"), fogDensity);
			glUniform3fv(glGetUniformLocation(myCustomShader.shaderProgram, "fogColor"), 1, glm::value_ptr(fogColor));
		}
		

		// lamp (eye space)
		glm::vec3 lampPosWorld = glm::vec3(getSceneModelMatrix() * glm::vec4(lampPosScene, 1.0f));
		glm::vec3 lampPosEye = glm::vec3(view * glm::vec4(lampPosWorld, 1.0f));
		glUniform3fv(lampPosEyeLoc, 1, glm::value_ptr(lampPosEye));
		glUniform1i(lampEnabledLoc, lampEnabled ? 1 : 0);

		// directional light (shadowed)
		lightRotation = glm::rotate(glm::mat4(1.0f), glm::radians(lightAngle), glm::vec3(0.0f, 1.0f, 0.0f));
		glUniform3fv(lightDirLoc, 1, glm::value_ptr(glm::inverseTranspose(glm::mat3(view * lightRotation)) * lightDir));

		glActiveTexture(GL_TEXTURE3);
		glBindTexture(GL_TEXTURE_2D, depthMapTexture);
		glUniform1i(glGetUniformLocation(myCustomShader.shaderProgram, "shadowMap"), 3);

		glUniformMatrix4fv(glGetUniformLocation(myCustomShader.shaderProgram, "lightSpaceTrMatrix"),
			1, GL_FALSE, glm::value_ptr(computeLightSpaceTrMatrix()));

		drawObjects(myCustomShader, false);

		// rain
		if (showRain) {
			rainShader.useShaderProgram();

			glUniformMatrix4fv(glGetUniformLocation(rainShader.shaderProgram, "view"),
				1, GL_FALSE, glm::value_ptr(view));
			glUniformMatrix4fv(glGetUniformLocation(rainShader.shaderProgram, "projection"),
				1, GL_FALSE, glm::value_ptr(projection));
			glUniform1f(glGetUniformLocation(rainShader.shaderProgram, "alpha"), 0.35f);

			glBindVertexArray(rainVAO);
			glLineWidth(2.0f);
			glDrawArrays(GL_LINES, 0, (GLsizei)rainLineVerts.size());
			glBindVertexArray(0);
		}

		// light cube (debug)
		lightShader.useShaderProgram();
		glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));

		model = lightRotation;
		model = glm::translate(model, 1.0f * lightDir);
		model = glm::scale(model, glm::vec3(0.05f, 0.05f, 0.05f));
		glUniformMatrix4fv(glGetUniformLocation(lightShader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));

		// lightCube.Draw(lightShader);

		glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
		glPointSize(1.0f);
	}
}


void cleanup() {
	glDeleteTextures(1, &depthMapTexture);
	glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glDeleteFramebuffers(1, &shadowMapFBO);

	if (rainVAO) glDeleteVertexArrays(1, &rainVAO);
	if (rainVBO) glDeleteBuffers(1, &rainVBO);

	glfwDestroyWindow(glWindow);
	glfwTerminate();
}

int main(int argc, const char* argv[]) {

	if (!initOpenGLWindow()) {
		glfwTerminate();
		return 1;
	}

	initOpenGLState();
	initObjects();
	initShaders();
	initUniforms();
	initFBO();

	srand((unsigned int)time(nullptr));
	initRain(myCamera.getCameraPosition());
	setupRainBuffers();
	uploadRainLines();

	glCheckError();

	lastFrame = (float)glfwGetTime(); // important

	while (!glfwWindowShouldClose(glWindow)) {

		float currentFrame = (float)glfwGetTime();
		float deltaTime = currentFrame - lastFrame;
		lastFrame = currentFrame;

		// cinematic 7 secunde
		updateCinematicCamera(deltaTime);

		updateBall(deltaTime);


		// input doar dupa cinematic
		processMovement();

		// coliziuni
		clampCameraToGroundAndBounds();

		// ploaie
		if (showRain) {
			updateRain(deltaTime, myCamera.getCameraPosition());
			uploadRainLines();
		}

		renderScene();

		glfwPollEvents();
		glfwSwapBuffers(glWindow);
	}

	cleanup();
	return 0;
}

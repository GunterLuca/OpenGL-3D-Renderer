# OpenGL 3D Renderer

Interactive 3D scene renderer built in C++ using modern OpenGL techniques.

## Overview
This project implements a real-time 3D rendering application that demonstrates core computer graphics concepts such as transformations, lighting, shading, and scene management. The application supports loading external models, applying textures, and rendering complex scenes with dynamic effects.

## Features

- Real-time rendering using **OpenGL**, **GLFW**, **GLEW**, and **GLM**
- Modular architecture with:
  - **Shader system**
  - **Camera system**
  - **Mesh & Model loading**
  - **SkyBox (cubemap rendering)**

- 3D model loading using **tinyobjloader**
- Texture loading using **stb_image**
- Shadow mapping using framebuffer and depth maps
- Skybox rendering using cubemaps

### Interaction
- Camera movement with keyboard and mouse
- Real-time scene navigation

### Rendering Modes
- Wireframe
- Point
- Fill

### Visual Effects
- Fog
- Night mode
- Rain simulation

### Animations
- Object animations (e.g. bouncing ball)
- Cinematic intro camera movement

### Lighting
- Dynamic lighting system with toggle options

## Technologies

- **C++**
- **OpenGL**
- **GLFW**
- **GLEW**
- **GLM**

## Project Structure

- `lab9/` – main source code and application logic  
- `lab9/shaders/` – GLSL shader programs  
- `lab9/objects/` – 3D models and materials  
- `lab9/skybox/` – cubemap textures  

## How to Run

1. Open the `.sln` file in **Visual Studio**
2. Select **x64** configuration
3. Build the project
4. Run the application

## Description

This project was developed as part of a computer graphics course and focuses on implementing a real-time 3D rendering pipeline with interactive features and visual effects.

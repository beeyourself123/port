#include <Shader.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#define STB_IMAGE_IMPLEMENTATION
#include <cmath>
#include <Shader.h>
#include <stb_image.h>
#include <Camera.h>
#include <Mesh.h>
#include <iostream>

unsigned int loadCubemap(vector<std::string> faces);
vector<Mesh> allMeshes;
vector<Mesh> createMesh(std::shared_ptr<const MeshAttributes> att, const Shader& shader, const vector<glm::mat4>& models, const vector<glm::vec4>& colors, bool addToAllMeshes = true);
void updateShaders(vector<Shader> shader, const glm::mat4 view = glm::mat4(1.0f), glm::mat4 projection = glm::mat4(1.0f));
void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow* window);
unsigned int loadTexture(const char* path);
void drawScene(vector<Mesh>& mesh);
vector<Vertex> loadData(const float* data, size_t floatCount, bool, bool);
void updatePortalTravel(vector<Mesh>& meshes);
AABB worldBounds(const Mesh& m);
// settingse
const unsigned int SCR_WIDTH = 1280;
const unsigned int SCR_HEIGHT = 800;
bool collisionDetection(Mesh m1, Mesh m2);
// camera
Camera camera(glm::vec3(3.0f, 0.0f, 7.0f));
Camera portalCam1(glm::vec3(0.0f, 0.0f, 0.0f));
Camera portalCam2(glm::vec3(0.0f, 0.0f, 0.0f));
float lastX = (float)SCR_WIDTH / 2.0;
float lastY = (float)SCR_HEIGHT / 2.0;
bool firstMouse = true;

// timing
float deltaTime = 0.0f;
float lastFrame = 0.0f;

vector<Mesh> portal;
float portal2dotLastFrame = 0;
float portal1dotLastFrame = 0;

int main()
{
    // glfw: initialize and configure
    // ------------------------------
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    // glfw window creation
    // --------------------
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "Portal", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    // tell GLFW to capture our mouse
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // glad: load all OpenGL function pointers
    // ---------------------------------------
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    // configure global opengl state
    // -----------------------------
    glEnable(GL_DEPTH_TEST);
    //glDepthFunc(GL_ALWAYS); // always pass the depth test (same effect as glDisable(GL_DEPTH_TEST))


    // build and compile shaders
    // -------------------------
    Shader basicShader("basic.vs", "basic.fs");
    Shader portableShader("portableObjs.vs", "portableObjs.fs", nullptr, "portableShader");

    vector<Shader> allShaders = { basicShader, portableShader };

    // set up vertex data (and buffer(s)) and configure vertex attributes
    // ------------------------------------------------------------------
    float cubeVertices[] = {
        -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
         0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
         0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
         0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
        -0.5f,  0.5f, -0.5f,  0.0f,  0.0f, -1.0f,
        -0.5f, -0.5f, -0.5f,  0.0f,  0.0f, -1.0f,

        -0.5f, -0.5f,  0.5f,  0.0f,  0.0f, 1.0f,
         0.5f, -0.5f,  0.5f,  0.0f,  0.0f, 1.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  0.0f, 1.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  0.0f, 1.0f,
        -0.5f,  0.5f,  0.5f,  0.0f,  0.0f, 1.0f,
        -0.5f, -0.5f,  0.5f,  0.0f,  0.0f, 1.0f,

        -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,
        -0.5f,  0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
        -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
        -0.5f, -0.5f, -0.5f, -1.0f,  0.0f,  0.0f,
        -0.5f, -0.5f,  0.5f, -1.0f,  0.0f,  0.0f,
        -0.5f,  0.5f,  0.5f, -1.0f,  0.0f,  0.0f,

         0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,
         0.5f,  0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
         0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
         0.5f, -0.5f, -0.5f,  1.0f,  0.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  1.0f,  0.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  1.0f,  0.0f,  0.0f,

        -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,
         0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
         0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
        -0.5f, -0.5f,  0.5f,  0.0f, -1.0f,  0.0f,
        -0.5f, -0.5f, -0.5f,  0.0f, -1.0f,  0.0f,

        -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,
         0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
         0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
        -0.5f,  0.5f,  0.5f,  0.0f,  1.0f,  0.0f,
        -0.5f,  0.5f, -0.5f,  0.0f,  1.0f,  0.0f
    };

    float planeVertices[] = {
        // positions          // texture Coords (note we set these higher than 1 (together with GL_REPEAT as texture wrapping mode). this will cause the floor texture to repeat)
         5.0f, -0.5f,  5.0f,  2.0f, 0.0f,
        -5.0f, -0.5f,  5.0f,  0.0f, 0.0f,
        -5.0f, -0.5f, -5.0f,  0.0f, 2.0f,

         5.0f, -0.5f,  5.0f,  2.0f, 0.0f,
        -5.0f, -0.5f, -5.0f,  0.0f, 2.0f,
         5.0f, -0.5f, -5.0f,  2.0f, 2.0f
    };

    float portalVertices[]{
        -0.5f, 0.0f, 0.0f,      // bottom-left
        -0.5f, 2.0f, 0.0f,      // top-left
         0.5f, 0.0f, 0.0f,      // bottom-right

         0.5f, 0.0f, 0.0f,      // bottom-right
        -0.5f, 2.0f, 0.0f,      // top-left
         0.5f, 2.0f, 0.0f,      // top-right
    };

    float skyboxVertices[] = {
        // positions          
        -1.0f,  1.0f, -1.0f,
        -1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,

        -1.0f, -1.0f,  1.0f,
        -1.0f, -1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f, -1.0f,
        -1.0f,  1.0f,  1.0f,
        -1.0f, -1.0f,  1.0f,

         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,

        -1.0f, -1.0f,  1.0f,
        -1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f, -1.0f,  1.0f,
        -1.0f, -1.0f,  1.0f,

        -1.0f,  1.0f, -1.0f,
         1.0f,  1.0f, -1.0f,
         1.0f,  1.0f,  1.0f,
         1.0f,  1.0f,  1.0f,
        -1.0f,  1.0f,  1.0f,
        -1.0f,  1.0f, -1.0f,

        -1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f,  1.0f,
         1.0f, -1.0f, -1.0f,
         1.0f, -1.0f, -1.0f,
        -1.0f, -1.0f,  1.0f,
         1.0f, -1.0f,  1.0f
    };


    /*
    // skybox VAO
    unsigned int skyboxVAO, skyboxVBO;
    glGenVertexArrays(1, &skyboxVAO);
    glGenBuffers(1, &skyboxVBO);
    glBindVertexArray(skyboxVAO);
    glBindBuffer(GL_ARRAY_BUFFER, skyboxVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), &skyboxVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glBindVertexArray(0);
    */

    /*
    // cube VAO
    unsigned int cubeVAO, cubeVBO;
    glGenVertexArrays(1, &cubeVAO);
    glGenBuffers(1, &cubeVBO);
    glBindVertexArray(cubeVAO);
    glBindBuffer(GL_ARRAY_BUFFER, cubeVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(cubeVertices), &cubeVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, 6 * sizeof(float), (void*)(3 * sizeof(float)));
    glBindVertexArray(0);

    
    // plane VAO
    unsigned int planeVAO, planeVBO;
    glGenVertexArrays(1, &planeVAO);
    glGenBuffers(1, &planeVBO);
    glBindVertexArray(planeVAO);
    glBindBuffer(GL_ARRAY_BUFFER, planeVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(planeVertices), &planeVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));
    glBindVertexArray(0);
    
    // portal VAO
    unsigned int portalVAO, portalVBO;
    glGenVertexArrays(1, &portalVAO);
    glGenBuffers(1, &portalVBO);
    glBindVertexArray(portalVAO);
    glBindBuffer(GL_ARRAY_BUFFER, portalVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(portalVertices), &portalVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glBindVertexArray(0);
    */

    glm::vec3 portalPositionA = glm::vec3(3.0f, -0.5f, 5.0f);
    glm::vec3 portalPositionB = glm::vec3(0.0f, 6.5f, 2.0f);

    vector<Vertex> cubeData = loadData(cubeVertices, sizeof(cubeVertices) / 4, true, false);
    vector<Vertex> portalData = loadData(portalVertices, sizeof(portalVertices) / 4, false, false);
    vector<Vertex> planeData = loadData(planeVertices, sizeof(planeVertices) / 4, false, true);

	vector<Mesh> cube;
    vector<Mesh> plane;
    vector<Mesh> portalFrame;

    vector<glm::mat4> cubeModel = {
        glm::translate(glm::mat4(1.0), glm::vec3(0.0f, 0.0f,  3.0f)) * glm::scale(glm::mat4(1.0), glm::vec3(0.7f)),
        glm::translate(glm::mat4(1.0), glm::vec3(5.0f, 0.0f, -10.0f)),
        glm::translate(glm::mat4(1.0), glm::vec3(5.0f, 1.0f, -10.0f)),
        glm::translate(glm::mat4(1.0), glm::vec3(0.0f, 1.0f, 3.0f)),
        glm::translate(glm::mat4(1.0), glm::vec3(0.0f, 4.0f, 5.0f)),
    };

    vector<glm::vec4> cubeColors = {
        glm::vec4(1.0f, 0.0f, 0.0f, 1.0f),
        glm::vec4(0.0f, 1.0f, 0.0f, 1.0f),
        glm::vec4(0.0f, 0.0f, 1.0f, 1.0f),
        glm::vec4(0.0f, 1.0f, 1.0f, 1.0f),
        glm::vec4(1.0f, 0.0f, 1.0f, 1.0f),
    };

    vector<glm::mat4> planeModel = {
        glm::scale(glm::mat4(1.0), glm::vec3(2.0, 2.0, 2.0)),
    };

    vector<glm::vec4> planeColors = {
        glm::vec4(0.3, 0.3, 0.3, 1.0)
    };

    vector<glm::mat4> portalModel = {
        glm::translate(glm::mat4(1.0f), portalPositionA),

        glm::translate(glm::mat4(1.0f), portalPositionB) *
		glm::rotate(glm::mat4(1.0f), glm::radians(90.0f), glm::vec3(1.0, 0.0, 0.0))
    };

    vector<glm::vec4> portalColors = {
        glm::vec4(1.0, 0.0, 0.0, 1.0),
        glm::vec4(0.0, 0.0, 1.0, 1.0)
    };

    vector<glm::mat4> portalFrameModel = {
        glm::translate(portalModel[0], glm::vec3(-0.55, 0, 0)) *
        glm::scale(glm::mat4(1.0f), glm::vec3(0.1, 1.0, 1.0)),
        glm::translate(portalModel[0], glm::vec3(0.55, 0, 0)) *
		glm::scale(glm::mat4(1.0f), glm::vec3(0.1, 1.0, 1.0)),
        glm::translate(portalModel[0], glm::vec3(0.0, 2.0, 0)) *
        glm::scale(glm::mat4(1.0f), glm::vec3(1.20, 0.1, 1.0)),

        glm::translate(portalModel[1], glm::vec3(-0.55, 0, 0))*
        glm::scale(glm::mat4(1.0f), glm::vec3(0.1, 1.0, 1.0)),
        glm::translate(portalModel[1], glm::vec3(0.55, 0, 0))*
        glm::scale(glm::mat4(1.0f), glm::vec3(0.1, 1.0, 1.0)),
        glm::translate(portalModel[1], glm::vec3(0.0, 2.0, 0)) *
        glm::scale(glm::mat4(1.0f), glm::vec3(1.20, 0.1, 1.0)),
    };

    vector<glm::vec4> portalFrameColors = {
        glm::vec4(0.0f),
        glm::vec4(0.0f),
        glm::vec4(0.0f),

        glm::vec4(1.0f, 0.0f, 0.0f, 1.0f),
        glm::vec4(1.0f, 0.0f, 0.0f, 1.0f),
        glm::vec4(1.0f, 0.0f, 0.0f, 1.0f),
    };

    auto cubeAttr = std::make_shared<MeshAttributes>(cubeData);
    auto planeAttr = std::make_shared<MeshAttributes>(planeData);
    auto portalAttr = std::make_shared<MeshAttributes>(portalData);

	cube = createMesh(cubeAttr, portableShader, cubeModel, cubeColors);
    plane = createMesh(planeAttr, basicShader, planeModel, planeColors);
	portalFrame = createMesh(portalAttr, basicShader, portalFrameModel, portalFrameColors);
    portal = createMesh(portalAttr, basicShader, portalModel, portalColors, false); // set to false to avoid adding portal meshes to allMeshes vec. They will be drawn separately.

    
    cout << "cube[0] geometry: " << cube[0].attributes.get() << endl;
    cout << "cube[1] geometry: " << cube[1].attributes.get() << endl;
        cout << cube[0].attributes.use_count() << endl;      
                cout << cube[1].attributes.use_count() << endl;   
    //Shader skyboxShader("sky.vs", "sky.fs");
 



    std::vector<GLubyte> stencil(SCR_WIDTH * SCR_HEIGHT);


    while (!glfwWindowShouldClose(window))
    {

        glEnable(GL_DEPTH_TEST);
        glEnable(GL_STENCIL_TEST);
        glStencilOp(GL_KEEP, GL_KEEP, GL_REPLACE);

        // per-frame time logic
        float currentFrame = glfwGetTime();
        deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // input
        processInput(window);

        glStencilMask(0xFF);
        glClearColor(0.1f, 0.1f, 0.1f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT | GL_STENCIL_BUFFER_BIT);

        float time = glfwGetTime();
        float amplitude = 5.0f;
        float speed = 0.2f;


        updatePortalTravel(allMeshes);
        glm::mat4 view = camera.GetViewMatrix();
        glm::mat4 model = glm::mat4(1.0f);
        glm::mat4 projection = glm::perspective(glm::radians(camera.Zoom), (float)SCR_WIDTH / (float)SCR_HEIGHT, 0.01f, 100.0f);

		updateShaders(allShaders, view, projection);

		// Set stencil values for the portal windows
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        glStencilMask(0xFF);
        glStencilFunc(GL_ALWAYS, 1, 0xFF);
		portal[0].draw();
        glStencilFunc(GL_ALWAYS, 2, 0xFF);
		portal[1].draw();
        glStencilMask(0x00);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);

        float angle = acos(glm::dot(portal[0].direction, portal[1].direction));
		//cout << "Angle between portals: " << glm::degrees(angle) << endl;
        // set up view matrices for the portal cameras
        glm::mat4 portal1Transform = portalModel[1] * glm::inverse(portalModel[0]);
        glm::vec3 portal1CamPos = glm::vec3(portal1Transform * glm::vec4(camera.Position, 1.0f));
        glm::vec3 portal1CamFront = glm::normalize(glm::vec3(portal1Transform * glm::vec4(camera.Front, 0.0f)));
        glm::vec3 portal1CamUp = glm::normalize(glm::vec3(portal1Transform * glm::vec4(camera.Up, 0.0f)));
        glm::mat4 portal1View = glm::lookAt(portal1CamPos, portal1CamPos + portal1CamFront, portal1CamUp);

        glm::mat4 portal2Transform = portalModel[0] * glm::inverse(portalModel[1]);
        glm::vec3 portal2CamPos = glm::vec3(portal2Transform * glm::vec4(camera.Position, 1.0f));
        glm::vec3 portal2CamFront = glm::normalize(glm::vec3(portal2Transform * glm::vec4(camera.Front, 0.0f)));
        glm::vec3 portal2CamUp = glm::normalize(glm::vec3(portal2Transform * glm::vec4(camera.Up, 0.0f)));
        glm::mat4 portal2View = glm::lookAt(portal2CamPos, portal2CamPos + portal2CamFront, portal2CamUp);

        // draw scene from the view of portals
        // view from portal 1
        glClear(GL_DEPTH_BUFFER_BIT);
        glStencilFunc(GL_ALWAYS, 1, 0xFF);
        updateShaders(allShaders, portal1View);
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        portal[0].draw();
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glStencilFunc(GL_EQUAL, 1, 0xFF);
        drawScene(allMeshes);

        // view from portal 2
        glClear(GL_DEPTH_BUFFER_BIT);
        glStencilFunc(GL_ALWAYS, 1, 0xFF);
        updateShaders(allShaders, portal2View);
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        portal[1].draw();
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glStencilFunc(GL_EQUAL, 2, 0xFF);
        drawScene(allMeshes);


        // draw scene from main camera
        glStencilFunc(GL_ALWAYS, 1, 0xFF);
        glClear(GL_DEPTH_BUFFER_BIT);
        updateShaders(allShaders, view);
        glColorMask(GL_FALSE, GL_FALSE, GL_FALSE, GL_FALSE);
        portal[0].draw();
        portal[1].draw();
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        drawScene(allMeshes);


        // skybox
        /*  
        glDepthFunc(GL_LEQUAL);
        skyboxShader.use();
        // ... set view and projection matrix
        view = glm::mat4(glm::mat3(camera.GetViewMatrix()));
        skyboxShader.setMat4("view", view);
        skyboxShader.setMat4("projection", projection);
        glEnable(GL_TEXTURE_CUBE_MAP_SEAMLESS);
        glBindVertexArray(skyboxVAO);
        glBindTexture(GL_TEXTURE_CUBE_MAP, cubemapTexture);
        glDrawArrays(GL_TRIANGLES, 0, 36);
        glDepthFunc(GL_LESS);
        */
               
        glfwSwapBuffers(window);
        glfwPollEvents();

    }


    glfwTerminate();
    return 0;




}


void drawScene(vector<Mesh>& mesh) {

	for (int i = 0; i < mesh.size(); i++) {

		if (mesh[i].shader.name == "portableShader") { // does the shader of the mesh match the portableShader? Then apply portal logic to the object

            glm::mat4 originalModel = mesh[i].model;

            float portal1Distance =  glm::distance(mesh[i].position, portal[0].position);
            float portal2Distance = glm::distance(mesh[i].position, portal[1].position);

			glm::vec3 portal2MeshVector = normalize(mesh[i].position - portal[1].position); // Vector from portal 2 to mesh
			float portal2DotCurrFrame = dot(portal[1].direction, portal2MeshVector); // Dot product between portal 2 normal and vector from portal 2 to mesh

            glm::vec3 portal1MeshVector = normalize(mesh[i].position - portal[0].position); // Vector from portal 1 to mesh
			float portal1DotCurrFrame = dot(portal[0].direction, portal1MeshVector); // Dot product between portal 1 normal and vector from portal 1 to mesh
			bool portal1Collision = collisionDetection(mesh[i], portal[0]);
			bool portal2Collision = collisionDetection(mesh[i], portal[1]);

            if (portal1Collision) {
                glm::mat4 newModel = portal[1].model * glm::inverse(portal[0].model) * originalModel;

                bool inFront;
                if (portal1DotCurrFrame >= 0) {
					inFront = true;

                }
                else {
					inFront = false;         

                }
                mesh[i].shader.use();
                mesh[i].shader.setVec3("portalPosition", portal[0].position);
				mesh[i].shader.setVec3("portalNormal", portal[0].direction);
                mesh[i].shader.setBool("inFront", inFront);
                mesh[i].draw();

                mesh[i].updateModel(newModel);
                mesh[i].shader.setBool("inFront", !inFront);
                mesh[i].shader.setVec3("portalPosition", portal[1].position);
                mesh[i].shader.setVec3("portalNormal", portal[1].direction);
                mesh[i].draw();
                mesh[i].updateModel(originalModel);
            }
                else if (portal2Collision) {
                    glm::mat4 newModel = portal[0].model * glm::inverse(portal[1].model) * originalModel;

                    bool inFront;
                    if (portal2DotCurrFrame >= 0) {
                        inFront = true;
         
                    }
                    else {
                        inFront = false;

                    }

                    mesh[i].shader.use();
                    mesh[i].shader.setVec3("portalPosition", portal[1].position);
                    mesh[i].shader.setVec3("portalNormal", portal[1].direction);
                    mesh[i].shader.setBool("inFront", inFront);
                    mesh[i].draw();

                    mesh[i].updateModel(newModel);
                    mesh[i].shader.setBool("inFront", !inFront);
                    mesh[i].shader.setVec3("portalPosition", portal[0].position);
                    mesh[i].shader.setVec3("portalNormal", portal[0].direction);
                    mesh[i].draw();
                    mesh[i].updateModel(originalModel);


                }
                else {
                    mesh[i].shader.use();
                    mesh[i].shader.setVec3("portalPosition", glm::vec3(0.0f));
                    mesh[i].shader.setVec3("portalNormal", glm::vec3(0.0f));
                    mesh[i].draw();
                }

        }
        else {
			mesh[i].draw();
        }
	}
}

void updatePortalTravel(vector<Mesh>& meshes) {
    for (auto& mesh : meshes) {
        if (mesh.shader.name != "portableShader") {
            continue; // Skip meshes that are not using the portableShader
        }
		bool traveledThroughPortal = false;
        for (int i = 0; i < 2; i++) {
            int p = (i == 0) ? 1 : 0; // Get the index of the other portal

            float portalMeshDist = glm::distance(mesh.position, portal[i].position);
            glm::vec3 portalMeshVec = normalize(mesh.position - portal[i].position);
            float portalMeshDotCurr = dot(portal[i].direction, portalMeshVec);
			bool portalCollision = collisionDetection(mesh, portal[i]);

			if ((portalMeshDotCurr < 0 && mesh.portalDotPrev[i] > 0 && portalCollision) ||
                (portalMeshDotCurr > 0 && mesh.portalDotPrev[i] < 0 && portalCollision)) {

				glm::mat4 newModel = portal[p].model * glm::inverse(portal[i].model) * mesh.model;
				mesh.updateModel(newModel);
                break;
			}
        }

        mesh.portalDotPrev[0] = dot(portal[0].direction, normalize(mesh.position - portal[0].position));
        mesh.portalDotPrev[1] = dot(portal[1].direction, normalize(mesh.position - portal[1].position));
    }
}

void updateShaders(vector<Shader> shader, glm::mat4 view, glm::mat4 projection) {
	for (int i = 0; i < shader.size(); i++) {
		shader[i].use();

        if (view != glm::mat4(1.0f)) {
            shader[i].setMat4("view", view);
        }
		if (projection != glm::mat4(1.0f)) {
			shader[i].setMat4("projection", projection);
		}
	}
}

vector<Mesh> createMesh(std::shared_ptr<const MeshAttributes> att, const Shader& shader, const vector<glm::mat4>& models, const vector<glm::vec4>& colors, bool addToAllMeshes) {
    
	vector<Mesh> meshes;
    for (int i = 0; i < models.size(); i++) {
        Mesh mesh = Mesh(att, shader, models[i], colors[i]);
        meshes.push_back(mesh);
        if (addToAllMeshes) {
            allMeshes.push_back(mesh);
        }
    }
    return meshes;
}
// process all input: query GLFW whether relevant keys are pressed/released this frame and react accordingly
void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
    {
        camera.ProcessKeyboard(FORWARD, deltaTime);
        portalCam2.ProcessKeyboard(FORWARD, deltaTime);
    }

    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
    {
        camera.ProcessKeyboard(BACKWARD, deltaTime);
        portalCam2.ProcessKeyboard(BACKWARD, deltaTime);
    }

    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
    {
        camera.ProcessKeyboard(LEFT, deltaTime);
        portalCam2.ProcessKeyboard(LEFT, deltaTime);
    }

    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
    {
        camera.ProcessKeyboard(RIGHT, deltaTime);
        portalCam2.ProcessKeyboard(RIGHT, deltaTime);
    }



    glm::vec3 worldUp(0.0f, 1.0f, 0.0f);
    glm::vec3 right = glm::normalize(glm::cross(allMeshes[0].direction, worldUp));
    glm::vec3 up = glm::normalize(glm::cross(right, allMeshes[0].direction));

    float moveSpeed = 2.0f;

    if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS) {
        allMeshes[0].updateModel(glm::translate(glm::mat4(1.0f), allMeshes[0].direction * moveSpeed * deltaTime) * allMeshes[0].model);
    }
    if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS) {
        allMeshes[0].updateModel(glm::translate(glm::mat4(1.0f), -allMeshes[0].direction * moveSpeed * deltaTime) * allMeshes[0].model);
    }
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS) {
        allMeshes[0].updateModel(glm::translate(glm::mat4(1.0f), -right * moveSpeed * deltaTime) * allMeshes[0].model);
    }
    if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS) {
        allMeshes[0].updateModel(glm::translate(glm::mat4(1.0f), right * moveSpeed * deltaTime) * allMeshes[0].model);
    }
    if (glfwGetKey(window, GLFW_KEY_K) == GLFW_PRESS) {
        allMeshes[0].updateModel(glm::translate(glm::mat4(1.0f), up * moveSpeed * deltaTime) * allMeshes[0].model);
    }
    if (glfwGetKey(window, GLFW_KEY_L) == GLFW_PRESS) {
        allMeshes[0].updateModel(glm::translate(glm::mat4(1.0f), -up * moveSpeed * deltaTime) * allMeshes[0].model);
    }

}

// glfw: whenever the window size changed (by OS or user resize) this callback function executes
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    // make sure the viewport matches the new window dimensions; note that width and 
    // height will be significantly larger than specified on retina displays.
    glViewport(0, 0, width, height);
}

// glfw: whenever the mouse moves, this callback is called
void mouse_callback(GLFWwindow* window, double xposIn, double yposIn)
{
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);

    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; // reversed since y-coordinates go from bottom to top

    lastX = xpos;
    lastY = ypos;

    camera.ProcessMouseMovement(xoffset, yoffset);
    portalCam2.ProcessMouseMovement(xoffset, yoffset);

}

// glfw: whenever the mouse scroll wheel scrolls, this callback is called
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    camera.ProcessMouseScroll(static_cast<float>(yoffset));
}

// AABB collision detection between two meshes
bool collisionDetection(Mesh m1, Mesh m2) {
    AABB a = m1.worldBounds;
    AABB b = m2.worldBounds;

    if (a.min.x < b.max.x && a.max.x > b.min.x &&
        a.min.y < b.max.y && a.max.y > b.min.y &&
        a.min.z < b.max.z && a.max.z > b.min.z) {
		cout << "Collision detected between " << m1.shader.name << " and " << m2.shader.name << endl;
        return true;
    }
    return false;
}

// utility function for loading a 2D texture from file
unsigned int loadTexture(char const* path)
{
    unsigned int textureID;
    glGenTextures(1, &textureID);

    int width, height, nrComponents;
    unsigned char* data = stbi_load(path, &width, &height, &nrComponents, 0);
    if (data)
    {
        GLenum format;
        if (nrComponents == 1)
            format = GL_RED;
        else if (nrComponents == 3)
            format = GL_RGB;
        else if (nrComponents == 4)
            format = GL_RGBA;

        glBindTexture(GL_TEXTURE_2D, textureID);
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);

        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT); // for this tutorial: use GL_CLAMP_TO_EDGE to prevent semi-transparent borders. Due to interpolation it takes texels from next repeat 
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

        stbi_image_free(data);
    }
    else
    {
        std::cout << "Texture failed to load at path: " << path << std::endl;
        stbi_image_free(data);
    }

    return textureID;
}


unsigned int loadCubemap(vector<std::string> faces)
{
    unsigned int textureID;
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_CUBE_MAP, textureID);

    int width, height, nrChannels;
    for (unsigned int i = 0; i < faces.size(); i++)
    {
        unsigned char* data = stbi_load(faces[i].c_str(), &width, &height, &nrChannels, 0);
        if (data)
        {
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i,
                0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data
            );
            stbi_image_free(data);
        }
        else
        {
            std::cout << "Cubemap tex failed to load at path: " << faces[i] << std::endl;
            stbi_image_free(data);
        }
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    return textureID;
}

vector<Vertex> loadData(const float* data, size_t floatCount, bool hasNormals = false, bool hasTexCoords = false)
{
    // one vertex may be 3-8 floats depending on whether normals and texture coordinates are present
    size_t floatsPerVertex = 3; 
    if (hasNormals)   floatsPerVertex += 3;
    if (hasTexCoords) floatsPerVertex += 2;

    size_t vertexCount = floatCount / floatsPerVertex; // number of total Vertex objects to be added for the mesh

    std::vector<Vertex> vertices;
    vertices.reserve(vertexCount);

    // add all vertices to the vector so that it's ready to be turned into a mesh
    for (size_t i = 0; i < vertexCount; ++i) {
        size_t offset = i * floatsPerVertex;
        Vertex v{};

        v.position = glm::vec3(data[offset], data[offset + 1], data[offset + 2]);
        offset += 3;

        if (hasNormals) {
            v.normal = glm::vec3(data[offset], data[offset + 1], data[offset + 2]);
            offset += 3;
        }
        else {
            v.normal = glm::vec3(0.0f);
        }

        if (hasTexCoords) {
            v.texCoord = glm::vec2(data[offset], data[offset + 1]);
        }
        else {
            v.texCoord = glm::vec2(0.0f);
        }

        vertices.push_back(v);
    }

    return vertices;
}
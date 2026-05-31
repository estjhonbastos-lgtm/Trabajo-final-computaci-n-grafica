//------- Ignore this ----------
#include<filesystem>
namespace fs = std::filesystem;
//------------------------------
#include<iostream>
#include<vector>
#include<glad/glad.h>
#include<GLFW/glfw3.h>
#include<stb/stb_image.h>
#include<glm/glm.hpp>
#include<glm/gtc/matrix_transform.hpp>
#include<glm/gtc/type_ptr.hpp>
#include"Texture.h"
#include"shaderClass.h"
#include"VAO.h"
#include"VBO.h"
#include"EBO.h"
#include"Camera.h"

const unsigned int width = 800;
const unsigned int height = 800;

GLfloat vertices[] =
{
    -0.5f, 0.0f,  0.5f,    1.0f,1.0f,1.0f,   0.0f, 0.0f,
    -0.5f, 0.0f, -0.5f,    1.0f,1.0f,1.0f,   0.0f, 1.0f,
     0.5f, 0.0f, -0.5f,    1.0f,1.0f,1.0f,   1.0f, 1.0f,
     0.5f, 0.0f,  0.5f,    1.0f,1.0f,1.0f,   1.0f, 0.0f,
     0.0f, 0.8f,  0.0f,    1.0f,1.0f,1.0f,   0.5f, 0.5f
};

GLuint indices[] =
{
    0, 1, 2,
    0, 2, 3,
    0, 1, 4,
    1, 2, 4,
    2, 3, 4,
    3, 0, 4
};

glm::vec3 bezier(float t, glm::vec3 p0, glm::vec3 p1, glm::vec3 p2)
{
    float u = 1.0f - t;
    return (u * u) * p0 + (2 * u * t) * p1 + (t * t) * p2;
}

int main()
{
    std::cout << "Directorio actual: " << fs::current_path() << std::endl;

    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(width, height, "YoutubeOpenGL", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    gladLoadGL();
    glViewport(0, 0, width, height);

    Shader shaderProgram("default.vert", "default.frag");

    VAO VAO1;
    VAO1.Bind();
    VBO VBO1(vertices, sizeof(vertices));
    EBO EBO1(indices, sizeof(indices));

    VAO1.LinkAttrib(VBO1, 0, 3, GL_FLOAT, 8 * sizeof(float), (void*)0);
    VAO1.LinkAttrib(VBO1, 1, 3, GL_FLOAT, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    VAO1.LinkAttrib(VBO1, 2, 2, GL_FLOAT, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    VAO1.Unbind();
    VBO1.Unbind();
    EBO1.Unbind();

    std::string texPath = "rocky_terrain_02_diff_4k.jpg";
    if (!fs::exists(texPath))
    {
        std::cout << "ERROR: No se encontro la textura en: "
            << fs::current_path() / texPath << std::endl;
        glfwTerminate();
        return -1;
    }

    stbi_set_flip_vertically_on_load(true);

    Texture rockyTex(
        texPath.c_str(),
        GL_TEXTURE_2D,
        GL_TEXTURE0,
        GL_RGB,
        GL_UNSIGNED_BYTE
    );
    rockyTex.texUnit(shaderProgram, "tex0", 0);

    // ===== BEZIER =====
    // Curva en el plano frontal de la piramide, bien visible
    // La camara se mueve por esta misma curva pero la ve porque
    // los puntos estan FRENTE a la piramide no rodeandola
    glm::vec3 p0 = glm::vec3(-2.0f, -0.5f, 3.0f);  // izquierda abajo
    glm::vec3 p1 = glm::vec3(0.0f, 2.5f, 3.0f);  // arriba centro
    glm::vec3 p2 = glm::vec3(2.0f, -0.5f, 3.0f);  // derecha abajo

    // Camara se mueve por una curva MAS ALEJADA (misma forma, mas atras)
    glm::vec3 c0 = glm::vec3(-2.0f, -0.5f, 6.0f);
    glm::vec3 c1 = glm::vec3(0.0f, 2.5f, 6.0f);
    glm::vec3 c2 = glm::vec3(2.0f, -0.5f, 6.0f);

    int numPuntos = 100;
    std::vector<GLfloat> bezierVertices;

    for (int i = 0; i <= numPuntos; i++)
    {
        float t = (float)i / (float)numPuntos;
        glm::vec3 punto = bezier(t, p0, p1, p2);

        bezierVertices.push_back(punto.x);
        bezierVertices.push_back(punto.y);
        bezierVertices.push_back(punto.z);
        // Color amarillo brillante
        bezierVertices.push_back(1.0f);
        bezierVertices.push_back(1.0f);
        bezierVertices.push_back(0.0f);
        bezierVertices.push_back(0.0f);
        bezierVertices.push_back(0.0f);
    }

    VAO bezierVAO;
    bezierVAO.Bind();
    VBO bezierVBO(bezierVertices.data(), bezierVertices.size() * sizeof(GLfloat));
    bezierVAO.LinkAttrib(bezierVBO, 0, 3, GL_FLOAT, 8 * sizeof(float), (void*)0);
    bezierVAO.LinkAttrib(bezierVBO, 1, 3, GL_FLOAT, 8 * sizeof(float), (void*)(3 * sizeof(float)));
    bezierVAO.LinkAttrib(bezierVBO, 2, 2, GL_FLOAT, 8 * sizeof(float), (void*)(6 * sizeof(float)));
    bezierVAO.Unbind();
    bezierVBO.Unbind();

    glEnable(GL_DEPTH_TEST);

    Camera camera(width, height, glm::vec3(0.0f, 0.0f, 2.0f));

    float t = 0.0f;
    float velocidad = 0.0001f;

    // La camara siempre mira al centro de la piramide
    glm::vec3 centro = glm::vec3(0.0f, 0.3f, 0.0f);

    while (!glfwWindowShouldClose(window))
    {
        glClearColor(0.07f, 0.13f, 0.17f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        // Avanzar t
        t += velocidad;
        if (t > 1.0f) t = 0.0f;

        // Camara se mueve por la curva ALEJADA (c0,c1,c2)
        // pero la curva visible esta mas cerca (p0,p1,p2)
        glm::vec3 posActual = bezier(t, c0, c1, c2);
        camera.Position = posActual;
        camera.Orientation = glm::normalize(centro - posActual);

        shaderProgram.Activate();
        camera.Matrix(45.0f, 0.1f, 100.0f, shaderProgram, "camMatrix");

        // Dibujar piramide con textura
        rockyTex.Bind();
        VAO1.Bind();
        glDrawElements(GL_TRIANGLES, sizeof(indices) / sizeof(int), GL_UNSIGNED_INT, 0);

        // Dibujar curva bezier visible en escena
        rockyTex.Unbind();
        glLineWidth(4.0f);
        bezierVAO.Bind();
        glDrawArrays(GL_LINE_STRIP, 0, numPuntos + 1);
        bezierVAO.Unbind();

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    VAO1.Delete();
    VBO1.Delete();
    EBO1.Delete();
    rockyTex.Delete();
    bezierVAO.Delete();
    bezierVBO.Delete();
    shaderProgram.Delete();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
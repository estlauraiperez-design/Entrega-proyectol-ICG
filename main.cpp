#include<iostream>
#include<glad/glad.h>
#include<GLFW/glfw3.h>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <cstddef>
#include <algorithm>
#include "ShaderClass.h"
#include "Origin.h"

struct VertexSquare {
    GLfloat pos[3];
    GLfloat color[4]; // RGBA
};

//  Variables Globales Modificadas para Interfaz y Movimiento 
static GLuint g_VAO_sq = 0, g_VBO_sq = 0, g_EBO_sq = 0;
static std::vector<VertexSquare> g_gridVerts;
static std::vector<GLuint> g_gridIndices;
static int g_gridCols = 80;
static int g_gridRows = 80;

static GLfloat g_baseColor[4] = { 0.1f, 0.1f, 0.1f, 1.0f }; // Fondo oscuro
static GLfloat g_lineColor[4] = { 0.5f, 0.5f, 0.5f, 1.0f }; // Línea estática gris

// Variables de la línea estática
static int g_line_x0 = 25, g_line_y0 = 12, g_line_x1 = 70, g_line_y1 = 25;

// Variables dinámicas del Círculo
static int g_circleX = 40;
static int g_circleY = 30;
static int g_circleRadius = 12;
static GLfloat g_circleColor[4] = { 0.0f, 1.0f, 1.0f, 1.0f }; // Cian inicial

// Estado de la Interfaz Virtual de Color (0 = Cian, 1 = Rojo, 2 = Verde, 3 = Amarillo)
static int g_selectedColorIndex = 0; 

static GLsizei g_squareIndexCount = 0;
static float g_startX = 0.0f, g_startY = 0.0f, g_cellW = 0.0f, g_cellH = 0.0f;

//  Funciones de Pintado y Algoritmia 

// Inicializa o actualiza los buffers en la GPU
static void CreateSquareVAO(GLuint& VAO, GLuint& VBO, GLuint& EBO,
    const VertexSquare* verts, size_t vertCount,
    const GLuint* indices, size_t indexCount)
{
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertCount * sizeof(VertexSquare), verts, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indexCount * sizeof(GLuint), indices, GL_STATIC_DRAW);

    GLsizei strideSquare = static_cast<GLsizei>(sizeof(VertexSquare));
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, strideSquare, (GLvoid*)offsetof(VertexSquare, pos));
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, strideSquare, (GLvoid*)offsetof(VertexSquare, color));
    glEnableVertexAttribArray(1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);
}

// Crea la cuadrícula base limpia
static void CreateGridSquares(std::vector<VertexSquare>& outVerts, std::vector<GLuint>& outIndices,
    int cols, int rows, float startX, float startY, float cellW, float cellH,
    const GLfloat color[4])
{
    outVerts.clear();
    outIndices.clear();
    outVerts.reserve(static_cast<size_t>(cols) * rows * 4);
    outIndices.reserve(static_cast<size_t>(cols) * rows * 6);

    for (int y = 0; y < rows; ++y) {
        for (int x = 0; x < cols; ++x) {
            float cx = startX + (x + 0.5f) * cellW;
            float cy = startY + (y + 0.5f) * cellH;
            float halfW = cellW * 0.5f;
            float halfH = cellH * 0.5f;

            VertexSquare v0 = { { cx + halfW, cy + halfH, 0.0f }, { color[0], color[1], color[2], color[3] } };
            VertexSquare v1 = { { cx + halfW, cy - halfH, 0.0f }, { color[0], color[1], color[2], color[3] } };
            VertexSquare v2 = { { cx - halfW, cy - halfH, 0.0f }, { color[0], color[1], color[2], color[3] } };
            VertexSquare v3 = { { cx - halfW, cy + halfH, 0.0f }, { color[0], color[1], color[2], color[3] } };

            GLuint base = static_cast<GLuint>(outVerts.size());
            outVerts.push_back(v0);
            outVerts.push_back(v1);
            outVerts.push_back(v2);
            outVerts.push_back(v3);

            outIndices.push_back(base + 0);
            outIndices.push_back(base + 1);
            outIndices.push_back(base + 2);
            outIndices.push_back(base + 0);
            outIndices.push_back(base + 2);
            outIndices.push_back(base + 3);
        }
    }
}

static void CreateGridSquaresForViewport(std::vector<VertexSquare>& outVerts, std::vector<GLuint>& outIndices,
    int cols, int rows, const GLfloat color[4],
    float& outStartX, float& outStartY, float& outCellW, float& outCellH)
{
    outCellW = 2.0f / static_cast<float>(cols);
    outCellH = 2.0f / static_cast<float>(rows);
    outStartX = -1.0f;
    outStartY = -1.0f;

    CreateGridSquares(outVerts, outIndices, cols, rows, outStartX, outStartY, outCellW, outCellH, color);
}

// Algoritmo de Bresenham para la línea estática
static void PaintLineBresenham(std::vector<VertexSquare>& verts, int cols, int rows,
    int x0, int y0, int x1, int y1, const GLfloat color[4])
{
    auto setCellColor = [&](int cx, int cy) {
        if (cx < 0 || cx >= cols || cy < 0 || cy >= rows) return;
        size_t cellIndex = static_cast<size_t>(cy) * cols + static_cast<size_t>(cx);
        size_t base = cellIndex * 4;
        for (size_t i = 0; i < 4; ++i) {
            verts[base + i].color[0] = color[0];
            verts[base + i].color[1] = color[1];
            verts[base + i].color[2] = color[2];
            verts[base + i].color[3] = color[3];
        }
    };

    int dx = std::abs(x1 - x0);
    int sx = x0 < x1 ? 1 : -1;
    int dy = -std::abs(y1 - y0);
    int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;

    while (true) {
        setCellColor(x0, y0);
        if (x0 == x1 && y0 == y1) break;
        int e2 = 2 * err;
        if (e2 >= dy) { err += dy; x0 += sx; }
        if (e2 <= dx) { err += dx; y0 += sy; }
    }
}

// Algoritmo de Bresenham Modificado para Círculo Relleno
static void PaintFilledCircleBresenham(std::vector<VertexSquare>& verts, int cols, int rows,
    int centerX, int centerY, int radius, const GLfloat color[4])
{
    if (radius <= 0) return;

    auto setCellColor = [&](int cx, int cy) {
        if (cx < 0 || cx >= cols || cy < 0 || cy >= rows) return;
        size_t cellIndex = static_cast<size_t>(cy) * cols + static_cast<size_t>(cx);
        size_t base = cellIndex * 4;
        for (size_t i = 0; i < 4; ++i) {
            verts[base + i].color[0] = color[0];
            verts[base + i].color[1] = color[1];
            verts[base + i].color[2] = color[2];
            verts[base + i].color[3] = color[3];
        }
    };

    auto paintScanline = [&](int xStart, int xEnd, int y) {
        if (xStart > xEnd) std::swap(xStart, xEnd);
        for (int x = xStart; x <= xEnd; ++x) {
            setCellColor(x, y);
        }
    };

    int x = 0;
    int y = radius;
    int d = 1 - radius;

    while (x <= y) {
        paintScanline(centerX - x, centerX + x, centerY + y);
        paintScanline(centerX - x, centerX + x, centerY - y);
        paintScanline(centerX - y, centerX + y, centerY + x);
        paintScanline(centerX - y, centerX + y, centerY - x);

        if (d < 0) {
            d += 2 * x + 3;
        } else {
            d += 2 * (x - y) + 5;
            --y;
        }
        ++x;
    }
}

//  Pintado de la Interfaz Gráfica del Panel de Control
// Dibuja un cuadro de control interactivo arriba a la izquierda
static void PaintInterface(std::vector<VertexSquare>& verts, int cols, int rows, int selectedIndex)
{
    auto setCellColor = [&](int cx, int cy, const GLfloat color[4]) {
        if (cx < 0 || cx >= cols || cy < 0 || cy >= rows) return;
        size_t cellIndex = static_cast<size_t>(cy) * cols + static_cast<size_t>(cx);
        size_t base = cellIndex * 4;
        for (size_t i = 0; i < 4; ++i) {
            verts[base + i].color[0] = color[0];
            verts[base + i].color[1] = color[1];
            verts[base + i].color[2] = color[2];
            verts[base + i].color[3] = color[3];
        }
    };

    GLfloat white[4] = { 0.9f, 0.9f, 0.9f, 1.0f };
    GLfloat darkGray[4] = { 0.2f, 0.2f, 0.2f, 1.0f };
    
    // Paleta de la interfaz
    GLfloat cian[4] = { 0.0f, 1.0f, 1.0f, 1.0f };
    GLfloat rojo[4] = { 1.0f, 0.0f, 0.0f, 1.0f };
    GLfloat verde[4] = { 0.0f, 1.0f, 0.0f, 1.0f };
    GLfloat amarillo[4] = { 1.0f, 1.0f, 0.0f, 1.0f };

    // 1. Dibujar fondo del contenedor de la interfaz (Fila superior izquierda)
    for (int y = rows - 5; y < rows - 1; ++y) {
        for (int x = 2; x < 22; ++x) {
            setCellColor(x, y, darkGray);
        }
    }

    // 2. Pintar los 4 botones selectores de color
    setCellColor(4, rows - 3, cian);
    setCellColor(8, rows - 3, rojo);
    setCellColor(12, rows - 3, verde);
    setCellColor(16, rows - 3, amarillo);

    // 3. Pintar indicador de selección (un marco blanco sobre el botón activo)
    int targetX = 4 + (selectedIndex * 4);
    setCellColor(targetX, rows - 2, white); // Marco arriba del color seleccionado
}

// Recreación completa del Viewport
static void RecreateGridForViewport(GLFWwindow* /*window*/)
{
    CreateGridSquaresForViewport(g_gridVerts, g_gridIndices, g_gridCols, g_gridRows, g_baseColor, g_startX, g_startY, g_cellW, g_cellH);

    // Pintar la línea fija
    PaintLineBresenham(g_gridVerts, g_gridCols, g_gridRows, g_line_x0, g_line_y0, g_line_x1, g_line_y1, g_lineColor);

    // Pintar el círculo relleno con sus coordenadas dinámicas
    PaintFilledCircleBresenham(g_gridVerts, g_gridCols, g_gridRows, g_circleX, g_circleY, g_circleRadius, g_circleColor);

    // Pintar los controles del menú en pantalla
    PaintInterface(g_gridVerts, g_gridCols, g_gridRows, g_selectedColorIndex);

    if (g_VAO_sq) {
        glDeleteVertexArrays(1, &g_VAO_sq);
        glDeleteBuffers(1, &g_VBO_sq);
        glDeleteBuffers(1, &g_EBO_sq);
        g_VAO_sq = g_VBO_sq = g_EBO_sq = 0;
    }

    CreateSquareVAO(g_VAO_sq, g_VBO_sq, g_EBO_sq, g_gridVerts.data(), g_gridVerts.size(), g_gridIndices.data(), g_gridIndices.size());
    g_squareIndexCount = static_cast<GLsizei>(g_gridIndices.size());
}

static void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    glViewport(0, 0, width, height);
    RecreateGridForViewport(window);
}

//  Sistema de Control por Teclado (Movimiento e Interfaz)
static void keyboard_callback(GLFWwindow* window, int key, int /*scancode*/, int action, int /*mods*/)
{
    if (action == GLFW_PRESS || action == GLFW_REPEAT) {
        switch (key) {
        case GLFW_KEY_ESCAPE:
            glfwSetWindowShouldClose(window, true);
            break;

        // Movimiento del círculo (Solo Izquierda y Derecha)
        case GLFW_KEY_LEFT:
            g_circleX = std::max(g_circleRadius + 1, g_circleX - 1);
            break;
        case GLFW_KEY_RIGHT:
            g_circleX = std::min(g_gridCols - g_circleRadius - 1, g_circleX + 1);
            break;

        // Control de Interfaz de Color: Flecha Arriba/Abajo navegan por la paleta
        case GLFW_KEY_UP:
            g_selectedColorIndex = (g_selectedColorIndex + 1) % 4;
            break;
        case GLFW_KEY_DOWN:
            g_selectedColorIndex = (g_selectedColorIndex - 1 + 4) % 4;
            break;
        }

        // Aplicar el color seleccionado en el panel al círculo de forma inmediata
        if (g_selectedColorIndex == 0) { // Cian
            g_circleColor[0] = 0.0f; g_circleColor[1] = 1.0f; g_circleColor[2] = 1.0f;
        } else if (g_selectedColorIndex == 1) { // Rojo
            g_circleColor[0] = 1.0f; g_circleColor[1] = 0.0f; g_circleColor[2] = 0.0f;
        } else if (g_selectedColorIndex == 2) { // Verde
            g_circleColor[0] = 0.0f; g_circleColor[1] = 1.0f; g_circleColor[2] = 0.0f;
        } else if (g_selectedColorIndex == 3) { // Amarillo
            g_circleColor[0] = 1.0f; g_circleColor[1] = 1.0f; g_circleColor[2] = 0.0f;
        }
    }
}

int main() {
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(800, 600, "OpenGL - Circulo Movible con Interfaz", nullptr, nullptr);
    if (window == nullptr) {
        std::cerr << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    gladLoadGL();

    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    
    // Registrar el manejador de la interfaz de teclado
    glfwSetKeyCallback(window, keyboard_callback);

    ShaderClass shader("vertex.vs", "fragment.fs");
    Origin origin;

    // Ejecuta el primer renderizado completo
    RecreateGridForViewport(window);

    glClearColor(0.2f, 0.3f, 0.3f, 1.0f);

    //  Render Loop Continuo
    while (!glfwWindowShouldClose(window)) {
        
        // Forzar actualización dinámica por fotograma (captura el movimiento por teclado)
        RecreateGridForViewport(window);

        glClear(GL_COLOR_BUFFER_BIT);
        shader.Activate(shader.ID);

        glBindVertexArray(g_VAO_sq);
        glDrawElements(GL_TRIANGLES, g_squareIndexCount, GL_UNSIGNED_INT, reinterpret_cast<void*>(0));

        origin.draw();
        
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    shader.Delete(shader.ID);
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}

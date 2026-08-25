// Librería para poder usar cout y mostrar mensajes en consola
#include<iostream>

// GLAD se encarga de cargar las funciones de OpenGL
#include<glad/glad.h>

// GLFW sirve para crear la ventana y manejar el contexto OpenGL
#include<GLFW/glfw3.h>


// Código del vertex shader
const char* vertexShaderSource =
"#version 330 core\n"                    // Versión de OpenGL que se va a usar
"layout (location = 0) in vec3 aPos;\n"  // Entrada del vértice (se conecta con el VAO)a
"void main()\n"                          // Función principal del shader
"{\n"
"    gl_Position = vec4(aPos, 1.0);\n"  // Posición final del vértice en pantalla
"}\0";                                  // Fin del vertex shader


// Código del fragment shader
const char* fragmentShaderSource =
"#version 330 core\n"                   // Versión de OpenGL
"out vec4 FragColor;\n"                 // Variable de salida del color
"void main()\n"                         // Función principal
"{\n"
"    FragColor = vec4(0.75f, 0.5f, 0.9f, 1.0f);\n" // Color del triángulo
"}\n\0";                                // Fin del fragment shader


int main()
{
	// Inicializa la librería GLFW
	glfwInit();

	// Define la versión mayor de OpenGL (3)
	glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);

	// Define la versión menor de OpenGL (.3)
	glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);

	// Usa el perfil core de OpenGL (funciones modernas)
	glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);


	// Crea la ventana de 800x800 píxeles
	GLFWwindow* window = glfwCreateWindow(800, 800, "YoutubeOpenGL", NULL, NULL);

	// Verifica si la ventana se creó bien
	if (window == NULL)
	{
		std::cout << "Failed to create GLFW window" << std::endl; // Mensaje de error
		glfwTerminate(); // Cierra GLFW
		return -1;       // Termina el programa
	}

	// Conecta OpenGL con la ventana creada
	glfwMakeContextCurrent(window);

	// Carga todas las funciones de OpenGL usando GLAD
	gladLoadGL();

	// Define el área donde se va a dibujar
	glViewport(0, 0, 800, 800);

	GLfloat vertices[] =
	{
	-0.5f, -0.5f * float(sqrt(3)) / 3, 0.0f, // Vértice izquierdo
	0.5f, -0.5f * float(sqrt(3)) / 3, 0.0f, // Vértice derecho
	0.0f,  0.5f * float(sqrt(3)) * 2 / 3, 0.0f, // Vértice superior
	-0.5f / 2, 0.5f * float(sqrt(3)) / 6, 0.0f, //interior izquierdo
	0.5f / 2, 0.5f * float(sqrt(3)) / 6, 0.0f, //interior derecho
	0.0f, -0.5f * float(sqrt(3)) / 3, 0.0f, //interior inferior
	};

	GLuint indices[] =
	{
	0, 3, 5, //Triangulo inferior izquierdo
	3, 2, 4, //Triangulo inferior derecho
	5, 4, 1 //Triangulo superior
	};


	// Crea el vertex shader
	GLuint vertexShader = glCreateShader(GL_VERTEX_SHADER);

	// Asigna el código al vertex shader
	glShaderSource(vertexShader, 1, &vertexShaderSource, NULL);

	// Compila el vertex shader
	glCompileShader(vertexShader);


	// Crea el fragment shader
	GLuint fragmentShader = glCreateShader(GL_FRAGMENT_SHADER);

	// Asigna el código al fragment shader
	glShaderSource(fragmentShader, 1, &fragmentShaderSource, NULL);

	// Compila el fragment shader
	glCompileShader(fragmentShader);


	// Crea el programa de shaders
	GLuint shaderProgram = glCreateProgram();

	// Une el vertex shader al programa
	glAttachShader(shaderProgram, vertexShader);

	// Une el fragment shader al programa
	glAttachShader(shaderProgram, fragmentShader);

	// Enlaza ambos shaders
	glLinkProgram(shaderProgram);

	// Borra el vertex shader porque ya no se necesita
	glDeleteShader(vertexShader);

	// Borra el fragment shader porque ya no se necesita
	glDeleteShader(fragmentShader);

	// Variables para el VAO y el VBO
	GLuint VAO, VBO, EBO;

	// Genera el VAO
	glGenVertexArrays(1, &VAO);

	// Genera el VBO
	glGenBuffers(1, &VBO);
	glGenBuffers(1, &EBO);

	// Activa el VAO
	glBindVertexArray(VAO);

	// Activa el VBO
	glBindBuffer(GL_ARRAY_BUFFER, VBO);

	// Copia los vértices a la memoria de la GPU
	glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(indices), indices, GL_STATIC_DRAW);
	// Le dice a OpenGL cómo leer los datos del VBO
	glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);

	// Habilita el atributo de vértice
	glEnableVertexAttribArray(0);

	// Desactiva el VBO
	glBindBuffer(GL_ARRAY_BUFFER, 0);

	// Desactiva el VAO
	glBindVertexArray(0);

	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, 0);

	// Ciclo principal de la ventana
	while (!glfwWindowShouldClose(window))
	{
		// Define el color del fondo
		glClearColor(1.0f, 0.7f, 0.8f, 1.0f);

		// Limpia la pantalla
		glClear(GL_COLOR_BUFFER_BIT);

		// Usa el programa de shaders
		glUseProgram(shaderProgram);

		// Activa el VAO del triángulo
		glBindVertexArray(VAO);

		// Dibuja el triángulo con 3 vértices
		glDrawElements(GL_TRIANGLES, 9, GL_UNSIGNED_INT, 0);

		// Muestra el dibujo en pantalla
		glfwSwapBuffers(window);

		// Revisa eventos como teclado o cerrar ventana
		glfwPollEvents();
	}

	// Elimina el VAO
	glDeleteVertexArrays(1, &VAO);

	// Elimina el VBO
	glDeleteBuffers(1, &VBO);

	glDeleteBuffers(1, &EBO);
	// Elimina el shader program
	glDeleteProgram(shaderProgram);

	// Cierra la ventana
	glfwDestroyWindow(window);

	// Finaliza GLFW
	glfwTerminate();

	// Finaliza el programa
	return 0;
}

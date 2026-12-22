#ifndef M_H
#define M_H

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <glm/gtc/matrix_transform.hpp>
#include <string>
#include <fstream>
#include <sstream>
#include <iostream>
#include <vector>
#include <Shader.h>
#include <memory>

struct Vertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec2 texCoord;
};

struct AABB {
	glm::vec4 min;
	glm::vec4 max;
};

using namespace std;

class MeshAttributes {
public:

    vector<Vertex> vertices;
    AABB localBounds = { glm::vec4(FLT_MAX), glm::vec4(-FLT_MAX) };
    unsigned int VAO, VBO;

    MeshAttributes(const std::vector<Vertex>& data) : vertices(data) {
        setupMesh();
        initBounds();
    };

private:
    void setupMesh() {
        glGenVertexArrays(1, &VAO);
        glGenBuffers(1, &VBO);

        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(Vertex), vertices.data(), GL_STATIC_DRAW);

        // vertex Positions
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
        // vertex normals
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, normal));
        // vertex texture coords
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)offsetof(Vertex, texCoord));
    }

    void initBounds() {
        for (const auto& vertex : vertices) {
            localBounds.min = glm::min(localBounds.min, glm::vec4(vertex.position, 1.0f));
            localBounds.max = glm::max(localBounds.max, glm::vec4(vertex.position, 1.0f));
        }
    }
};

class Mesh {
public:

    std::shared_ptr<const MeshAttributes> attributes;
    Shader shader;

    glm::mat4 model;
	glm::vec3 position = glm::vec3(0.0f, 0.0f, 0.0f);
    glm::vec4 color = glm::vec4(1.0f, 1.0f, 0.0f, 1.0f);
	AABB worldBounds;

    float portalDotPrev[2] = { 0.0f, 0.0f }; // dot product values from the previous frame for each portal, used to determine if the mesh has crossed through a portal
    glm::vec3 direction = glm::vec3(0.0f, 0.0f, 1.0f);

    Mesh(std::shared_ptr<const MeshAttributes> attr, const Shader& shader, glm::mat4 model, glm::vec4 color = glm::vec4(1.0f, 1.0f, 0.0f, 1.0f))
        : attributes(attr), shader(shader), color(color)
    {
        updateModel(model);
    }

    // transform the AABB of a mesh from model space to world space
    AABB updateBounds() {
        glm::vec3 lo = glm::vec3(this->attributes->localBounds.min);
        glm::vec3 hi = glm::vec3(this->attributes->localBounds.max);

        glm::vec3 newMin(FLT_MAX);
        glm::vec3 newMax(-FLT_MAX);

        // find all combinations of values to generate the 8 corners of the AABB and transform them to world space
        for (int i = 0; i < 8; i++) {
            glm::vec3 corner(
                (i & 1) ? hi.x : lo.x,
                (i & 2) ? hi.y : lo.y,
                (i & 4) ? hi.z : lo.z
            );

            glm::vec3 p = glm::vec3(this->model * glm::vec4(corner, 1.0f));

            newMin = glm::min(newMin, p);
            newMax = glm::max(newMax, p);
        }

        return { glm::vec4(newMin, 1.0f), glm::vec4(newMax, 1.0f) };
    }

	void updateModel(glm::mat4 model) {
		this->model = model;
        this->position = glm::vec3(model[3]);
        this->direction = glm::normalize(glm::vec3(model * glm::vec4(0.0f, 0.0f, 1.0f, 0.0f)));
        this->worldBounds = updateBounds();
	}

    void draw() {
        shader.use();
        glBindVertexArray(attributes->VAO);
        shader.setMat4("model", this->model);
        shader.setVec4("color", this->color);
        glDrawArrays(GL_TRIANGLES, 0, static_cast<GLsizei>(attributes->vertices.size()));


        glBindVertexArray(0);
    }


private:
/*
        vector<Vertex> loadData(const float* data, size_t floatCount, bool hasNormals = false, bool hasTexCoords = false)
    {
        size_t floatsPerVertex = 3; // position always present
        if (hasNormals)   floatsPerVertex += 3;
        if (hasTexCoords) floatsPerVertex += 2;

        size_t vertexCount = floatCount / floatsPerVertex;

        std::vector<Vertex> vertices;
        vertices.reserve(vertexCount);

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
        */
};



#endif
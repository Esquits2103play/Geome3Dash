#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

// Shaders OpenGL ES compatibles con Android y Windows
static const char* VERTEX_SHADER = R"(
    attribute vec4 a_position;
    attribute vec4 a_color;
    varying vec4 v_color;
    uniform mat4 u_mvp;
    void main() {
        gl_Position = u_mvp * a_position;
        v_color = a_color;
    }
)";

static const char* FRAGMENT_SHADER = R"(
    #ifdef GL_ES
    precision mediump float;
    #endif
    varying vec4 v_color;
    void main() {
        gl_FragColor = v_color;
    }
)";

class Layer3D : public CCNode {
public:
    PlayLayer* m_playLayer = nullptr;
    CCGLProgram* m_shader = nullptr;
    GLint m_mvpLoc = -1;

    static Layer3D* create(PlayLayer* pl) {
        auto ret = new Layer3D();
        if (ret && ret->init(pl)) {
            ret->autorelease();
            return ret;
        }
        CC_SAFE_DELETE(ret);
        return nullptr;
    }

    bool init(PlayLayer* pl) {
        if (!CCNode::init()) return false;
        m_playLayer = pl;

        m_shader = new CCGLProgram();
        m_shader->initWithVertexShaderByteArray(VERTEX_SHADER, FRAGMENT_SHADER);
        m_shader->addAttribute("a_position", 0);
        m_shader->addAttribute("a_color", 1);
        m_shader->link();
        m_shader->updateUniforms();
        m_mvpLoc = glGetUniformLocation(m_shader->getProgram(), "u_mvp");
        return true;
    }

    ~Layer3D() {
        CC_SAFE_RELEASE(m_shader);
    }

    void drawCube(const kmMat4& vp, float cx, float cy, float cz, float size, float rotZ, float r, float g, float b) {
        float h = size * 0.5f;

        // 8 vértices del cubo
        kmVec3 pts[8] = {
            {-h, -h, -h}, { h, -h, -h}, { h,  h, -h}, {-h,  h, -h},
            {-h, -h,  h}, { h, -h,  h}, { h,  h,  h}, {-h,  h,  h}
        };

        // Matriz modelo (traslación + rotación Z)
        kmMat4 trans, rot, model, mvp;
        kmMat4Translation(&trans, cx, cy, cz);
        kmMat4RotationZ(&rot, CC_DEGREES_TO_RADIANS(-rotZ));
        kmMat4Multiply(&model, &trans, &rot);
        kmMat4Multiply(&mvp, &vp, &model);

        glUniformMatrix4fv(m_mvpLoc, 1, GL_FALSE, mvp.mat);

        // Índices de las 6 caras (36 vértices)
        const int idx[36] = {
            4,5,6, 4,6,7, // Frente (más claro)
            1,0,3, 1,3,2, // Atrás
            3,7,6, 3,6,2, // Arriba (brillo)
            0,1,5, 0,5,4, // Abajo (sombra)
            1,2,6, 1,6,5, // Derecha
            0,4,7, 0,7,3  // Izquierda
        };

        // Sombreado por cara para notar el volumen 3D
        const float shade[6] = { 1.0f, 0.55f, 1.15f, 0.45f, 0.8f, 0.7f };

        GLfloat verts[36 * 3];
        GLfloat cols[36 * 4];

        for (int i = 0; i < 36; i++) {
            int face = i / 6;
            float s = shade[face];
            kmVec3 p = pts[idx[i]];
            verts[i * 3 + 0] = p.x;
            verts[i * 3 + 1] = p.y;
            verts[i * 3 + 2] = p.z;

            cols[i * 4 + 0] = std::min(1.0f, r * s);
            cols[i * 4 + 1] = std::min(1.0f, g * s);
            cols[i * 4 + 2] = std::min(1.0f, b * s);
            cols[i * 4 + 3] = 1.0f;
        }

        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 0, verts);
        glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, 0, cols);
        glDrawArrays(GL_TRIANGLES, 0, 36);
    }

    void draw() override {
        if (!m_playLayer || !m_playLayer->m_player1 || !m_shader) return;

        CCSize winSize = CCDirector::sharedDirector()->getWinSize();
        float aspect = winSize.width / winSize.height;

        CCPoint pPos = m_playLayer->m_player1->getPosition();

        // Matrices de proyección 3D y cámara siguiendo al jugador
        kmMat4 proj, view, vp;
        kmMat4PerspectiveProjection(&proj, 60.0f, aspect, 1.0f, 2500.0f);

        kmVec3 eye = { pPos.x - 130.0f, pPos.y + 85.0f, 190.0f };
        kmVec3 center = { pPos.x + 110.0f, pPos.y + 15.0f, 0.0f };
        kmVec3 up = { 0.0f, 1.0f, 0.0f };
        kmMat4LookAt(&view, &eye, &center, &up);
        kmMat4Multiply(&vp, &proj, &view);

        // Preparamos estado OpenGL para 3D
        glEnable(GL_DEPTH_TEST);
        glClear(GL_DEPTH_BUFFER_BIT);

        m_shader->use();
        glEnableVertexAttribArray(0);
        glEnableVertexAttribArray(1);

        // 1. Dibujamos el cubo del jugador en 3D (color verde/cian brillante)
        drawCube(vp, pPos.x, pPos.y, 0.0f, 30.0f, m_playLayer->m_player1->getRotation(), 0.2f, 0.95f, 0.4f);

        // 2. Dibujamos los objetos cercanos del nivel en 3D
        if (m_playLayer->m_objects) {
            CCObject* obj = nullptr;
            CCARRAY_FOREACH(m_playLayer->m_objects, obj) {
                auto gObj = static_cast<GameObject*>(obj);
                if (!gObj) continue;

                CCPoint oPos = gObj->getPosition();
                // Solo renderizamos lo que está cerca del jugador para mantener 60+ FPS
                if (std::abs(oPos.x - pPos.x) > 650.0f) continue;

                if (gObj->m_objectType == GameObjectType::Hazard) {
                    // Pinchos en rojo
                    drawCube(vp, oPos.x, oPos.y, 0.0f, 24.0f, gObj->getRotation(), 0.95f, 0.2f, 0.25f);
                } else if (gObj->m_objectType == GameObjectType::Solid) {
                    // Bloques sólidos en azul/morado
                    drawCube(vp, oPos.x, oPos.y, 0.0f, 30.0f, gObj->getRotation(), 0.35f, 0.45f, 0.95f);
                }
            }
        }

        // 3. Dibujamos el suelo en 3D debajo del jugador
        drawCube(vp, pPos.x + 150.0f, -15.0f, 0.0f, 30.0f, 0.0f, 0.15f, 0.2f, 0.35f);

        glDisableVertexAttribArray(0);
        glDisableVertexAttribArray(1);
        glDisable(GL_DEPTH_TEST);
    }
};

class $modify(MyPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) {
            return false;
        }

        // Ocultamos ligeramente la capa 2D para que resalte la vista 3D
        if (this->m_objectLayer) {
            this->m_objectLayer->setVisible(false);
        }

        // Añadimos nuestro renderizador 3D encima
        auto layer3d = Layer3D::create(this);
        layer3d->setZOrder(100);
        this->addChild(layer3d);

        return true;
    }
};

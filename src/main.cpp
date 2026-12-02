#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;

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
        m_shader->addAttribute("a_position", kCCVertexAttrib_Position);
        m_shader->addAttribute("a_color", kCCVertexAttrib_Color);
        m_shader->link();
        m_shader->updateUniforms();
        m_mvpLoc = glGetUniformLocation(m_shader->getProgram(), "u_mvp");
        return true;
    }

    ~Layer3D() {
        CC_SAFE_RELEASE(m_shader);
    }

    void drawBox(const kmMat4& vp, float cx, float cy, float cz, float sx, float sy, float sz, float rotZ, float r, float g, float b) {
        float hx = sx * 0.5f;
        float hy = sy * 0.5f;
        float hz = sz * 0.5f;

        kmVec3 pts[8] = {
            {-hx, -hy, -hz}, { hx, -hy, -hz}, { hx,  hy, -hz}, {-hx,  hy, -hz},
            {-hx, -hy,  hz}, { hx, -hy,  hz}, { hx,  hy,  hz}, {-hx,  hy,  hz}
        };

        kmMat4 trans, rot, model, mvp;
        kmMat4Translation(&trans, cx, cy, cz);
        kmMat4RotationZ(&rot, CC_DEGREES_TO_RADIANS(-rotZ));
        kmMat4Multiply(&model, &trans, &rot);
        kmMat4Multiply(&mvp, &vp, &model);

        glUniformMatrix4fv(m_mvpLoc, 1, GL_FALSE, mvp.mat);

        const int idx[36] = {
            4,5,6, 4,6,7, // Frente
            1,0,3, 1,3,2, // Atrás
            3,7,6, 3,6,2, // Arriba
            0,1,5, 0,5,4, // Abajo
            1,2,6, 1,6,5, // Derecha
            0,4,7, 0,7,3  // Izquierda
        };

        const float shade[6] = { 1.0f, 0.5f, 1.2f, 0.4f, 0.85f, 0.7f };

        GLfloat verts[36 * 3];
        GLfloat cols[36 * 4];

        for (int i = 0; i < 36; i++) {
            float s = shade[i / 6];
            kmVec3 p = pts[idx[i]];
            verts[i * 3 + 0] = p.x;
            verts[i * 3 + 1] = p.y;
            verts[i * 3 + 2] = p.z;

            cols[i * 4 + 0] = std::min(1.0f, r * s);
            cols[i * 4 + 1] = std::min(1.0f, g * s);
            cols[i * 4 + 2] = std::min(1.0f, b * s);
            cols[i * 4 + 3] = 1.0f;
        }

        glVertexAttribPointer(kCCVertexAttrib_Position, 3, GL_FLOAT, GL_FALSE, 0, verts);
        glVertexAttribPointer(kCCVertexAttrib_Color, 4, GL_FLOAT, GL_FALSE, 0, cols);
        glDrawArrays(GL_TRIANGLES, 0, 36);
    }

    void drawPyramid(const kmMat4& vp, float cx, float cy, float cz, float size, float rotZ, float r, float g, float b) {
        float h = size * 0.5f;

        // 4 esquinas de la base y 1 punta superior
        kmVec3 pts[5] = {
            {-h, -h, -h}, { h, -h, -h}, { h, -h,  h}, {-h, -h,  h}, // Base
            { 0.0f,  h, 0.0f}                                       // Punta
        };

        kmMat4 trans, rot, model, mvp;
        kmMat4Translation(&trans, cx, cy, cz);
        kmMat4RotationZ(&rot, CC_DEGREES_TO_RADIANS(-rotZ));
        kmMat4Multiply(&model, &trans, &rot);
        kmMat4Multiply(&mvp, &vp, &model);

        glUniformMatrix4fv(m_mvpLoc, 1, GL_FALSE, mvp.mat);

        // 4 caras triangulares + 2 triángulos de base (18 vértices)
        const int idx[18] = {
            3, 2, 4, // Frente
            2, 1, 4, // Derecha
            1, 0, 4, // Atrás
            0, 3, 4, // Izquierda
            0, 1, 2, 0, 2, 3 // Base
        };

        const float shade[6] = { 1.05f, 0.85f, 0.55f, 0.75f, 0.4f, 0.4f };

        GLfloat verts[18 * 3];
        GLfloat cols[18 * 4];

        for (int i = 0; i < 18; i++) {
            float s = shade[i / 3];
            kmVec3 p = pts[idx[i]];
            verts[i * 3 + 0] = p.x;
            verts[i * 3 + 1] = p.y;
            verts[i * 3 + 2] = p.z;

            cols[i * 4 + 0] = std::min(1.0f, r * s);
            cols[i * 4 + 1] = std::min(1.0f, g * s);
            cols[i * 4 + 2] = std::min(1.0f, b * s);
            cols[i * 4 + 3] = 1.0f;
        }

        glVertexAttribPointer(kCCVertexAttrib_Position, 3, GL_FLOAT, GL_FALSE, 0, verts);
        glVertexAttribPointer(kCCVertexAttrib_Color, 4, GL_FLOAT, GL_FALSE, 0, cols);
        glDrawArrays(GL_TRIANGLES, 0, 18);
    }

    void draw() override {
        if (!m_playLayer || !m_playLayer->m_player1 || !m_shader) return;

        // Ocultamos solo el jugador 2D original
        m_playLayer->m_player1->setVisible(false);

        CCSize winSize = CCDirector::sharedDirector()->getWinSize();
        float aspect = winSize.width / winSize.height;
        CCPoint pPos = m_playLayer->m_player1->getPosition();

        kmMat4 proj, view, vp;
        kmMat4PerspectiveProjection(&proj, 60.0f, aspect, 1.0f, 2500.0f);

        kmVec3 eye = { pPos.x - 125.0f, pPos.y + 80.0f, 185.0f };
        kmVec3 center = { pPos.x + 115.0f, pPos.y + 15.0f, 0.0f };
        kmVec3 up = { 0.0f, 1.0f, 0.0f };
        kmMat4LookAt(&view, &eye, &center, &up);
        kmMat4Multiply(&vp, &proj, &view);

        glEnable(GL_DEPTH_TEST);
        glClear(GL_DEPTH_BUFFER_BIT);

        m_shader->use();
        ccGLEnableVertexAttribs(kCCVertexAttribFlag_Position | kCCVertexAttribFlag_Color);

        // Color real del jugador
        ccColor3B pCol = m_playLayer->m_player1->getColor();
        float pr = pCol.r / 255.0f;
        float pg = pCol.g / 255.0f;
        float pb = pCol.b / 255.0f;

        // 1. Cubo del jugador en 3D con su color real
        drawBox(vp, pPos.x, pPos.y, 0.0f, 30.0f, 30.0f, 30.0f, m_playLayer->m_player1->getRotation(), pr, pg, pb);

        // 2. Objetos cercanos en 3D
        if (m_playLayer->m_objects) {
            for (auto gObj : CCArrayExt<GameObject*>(m_playLayer->m_objects)) {
                if (!gObj) continue;
                gObj->setVisible(false); // Ocultamos el sprite 2D

                CCPoint oPos = gObj->getPosition();
                if (std::abs(oPos.x - pPos.x) > 700.0f) continue;

                if (gObj->m_objectType == GameObjectType::Hazard) {
                    // Pinchos en forma de pirámide 3D
                    drawPyramid(vp, oPos.x, oPos.y, 0.0f, 28.0f, gObj->getRotation(), 0.95f, 0.15f, 0.25f);
                } else if (gObj->m_objectType == GameObjectType::Solid) {
                    // Bloques sólidos con profundidad
                    drawBox(vp, oPos.x, oPos.y, 0.0f, 30.0f, 30.0f, 45.0f, gObj->getRotation(), 0.25f, 0.55f, 0.95f);
                }
            }
        }

        // 3. Pista/suelo 3D continuo debajo del jugador
        drawBox(vp, pPos.x + 250.0f, -15.0f, 0.0f, 1400.0f, 30.0f, 90.0f, 0.0f, 0.12f, 0.18f, 0.35f);

        // Restauramos el estado OpenGL de Cocos2d-x para no romper el menú de pausa
        glDisable(GL_DEPTH_TEST);
        ccGLEnableVertexAttribs(kCCVertexAttribFlag_Position | kCCVertexAttribFlag_Color | kCCVertexAttribFlag_TexCoords);
        ccGLBindTexture2D(0);
    }
};

class $modify(MyPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) {
            return false;
        }

        // Lo colocamos detrás de la interfaz (m_uiLayer) para no tapar el botón de pausa
        auto layer3d = Layer3D::create(this);
        layer3d->setZOrder(1);
        this->addChild(layer3d);

        return true;
    }
};

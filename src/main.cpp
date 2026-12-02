#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>
#include <Geode/modify/PlayerObject.hpp>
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

class $modify(MyPlayerObject, PlayerObject) {
    void setVisible(bool visible) {
        PlayerObject::setVisible(false);
    }
};

class Layer3D : public CCNode {
public:
    PlayLayer* m_playLayer = nullptr;
    CCGLProgram* m_shader = nullptr;
    GLint m_mvpLoc = -1;
    float m_winSpin = 0.0f;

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

    ~Layer3D() { CC_SAFE_RELEASE(m_shader); }

    void drawBox(const kmMat4& vp, float cx, float cy, float cz, float sx, float sy, float sz, float rotZ, float r, float g, float b, bool withOutline = true, float rotY = 0.0f) {
        float hx = sx * 0.5f, hy = sy * 0.5f, hz = sz * 0.5f;
        kmVec3 pts[8] = {
            {-hx, -hy, -hz}, { hx, -hy, -hz}, { hx,  hy, -hz}, {-hx,  hy, -hz},
            {-hx, -hy,  hz}, { hx, -hy,  hz}, { hx,  hy,  hz}, {-hx,  hy,  hz}
        };
        kmMat4 trans, rZ, rY, rot, model, mvp;
        kmMat4Translation(&trans, cx, cy, cz);
        kmMat4RotationZ(&rZ, CC_DEGREES_TO_RADIANS(-rotZ));
        kmMat4RotationY(&rY, CC_DEGREES_TO_RADIANS(rotY));
        kmMat4Multiply(&rot, &rY, &rZ);
        kmMat4Multiply(&model, &trans, &rot);
        kmMat4Multiply(&mvp, &vp, &model);
        glUniformMatrix4fv(m_mvpLoc, 1, GL_FALSE, mvp.mat);

        const int idx[36] = { 4,5,6, 4,6,7, 1,0,3, 1,3,2, 3,7,6, 3,6,2, 0,1,5, 0,5,4, 1,2,6, 1,6,5, 0,4,7, 0,7,3 };
        const float shade[6] = { 1.15f, 0.65f, 1.3f, 0.5f, 0.9f, 0.85f };
        GLfloat verts[36 * 3], cols[36 * 4];
        for (int i = 0; i < 36; i++) {
            float s = shade[i / 6];
            kmVec3 p = pts[idx[i]];
            verts[i * 3] = p.x; verts[i * 3 + 1] = p.y; verts[i * 3 + 2] = p.z;
            cols[i * 4] = std::min(1.0f, r * s); cols[i * 4 + 1] = std::min(1.0f, g * s); cols[i * 4 + 2] = std::min(1.0f, b * s); cols[i * 4 + 3] = 1.0f;
        }
        glVertexAttribPointer(kCCVertexAttrib_Position, 3, GL_FLOAT, GL_FALSE, 0, verts);
        glVertexAttribPointer(kCCVertexAttrib_Color, 4, GL_FLOAT, GL_FALSE, 0, cols);
        glDrawArrays(GL_TRIANGLES, 0, 36);

        if (withOutline) {
            const int edges[24] = { 0,1, 1,2, 2,3, 3,0, 4,5, 5,6, 6,7, 7,4, 0,4, 1,5, 2,6, 3,7 };
            GLfloat lineVerts[24 * 3], lineCols[24 * 4];
            for (int i = 0; i < 24; i++) {
                kmVec3 p = pts[edges[i]];
                lineVerts[i * 3] = p.x; lineVerts[i * 3 + 1] = p.y; lineVerts[i * 3 + 2] = p.z;
                lineCols[i * 4] = 1.0f; lineCols[i * 4 + 1] = 1.0f; lineCols[i * 4 + 2] = 1.0f; lineCols[i * 4 + 3] = 0.7f;
            }
            glLineWidth(2.0f);
            glVertexAttribPointer(kCCVertexAttrib_Position, 3, GL_FLOAT, GL_FALSE, 0, lineVerts);
            glVertexAttribPointer(kCCVertexAttrib_Color, 4, GL_FLOAT, GL_FALSE, 0, lineCols);
            glDrawArrays(GL_LINES, 0, 24);
        }
    }

    void drawDetailedCube(const kmMat4& vp, float cx, float cy, float cz, float rotZ, float rotY, float r1, float g1, float b1, float r2, float g2, float b2) {
        drawBox(vp, cx, cy, cz, 30.0f, 30.0f, 30.0f, rotZ, r1, g1, b1, true, rotY);
        float radZ = CC_DEGREES_TO_RADIANS(-rotZ);
        float c = std::cos(radZ), s = std::sin(radZ);
        auto toWorld = [&](float lx, float ly, float lz) -> kmVec3 { return { cx + (lx * c - ly * s), cy + (lx * s + ly * c), cz + lz }; };

        kmVec3 faceCenter = toWorld(0.0f, 0.0f, 15.6f);
        drawBox(vp, faceCenter.x, faceCenter.y, faceCenter.z, 22.0f, 22.0f, 0.8f, rotZ, r2, g2, b2, false, rotY);

        kmVec3 eyeL = toWorld(-5.5f, 4.0f, 16.8f), eyeR = toWorld(5.5f, 4.0f, 16.8f);
        drawBox(vp, eyeL.x, eyeL.y, eyeL.z, 5.5f, 5.5f, 1.0f, rotZ, 0.08f, 0.08f, 0.1f, false, rotY);
        drawBox(vp, eyeR.x, eyeR.y, eyeR.z, 5.5f, 5.5f, 1.0f, rotZ, 0.08f, 0.08f, 0.1f, false, rotY);

        kmVec3 pupL = toWorld(-5.0f, 4.5f, 17.8f), pupR = toWorld(6.0f, 4.5f, 17.8f);
        drawBox(vp, pupL.x, pupL.y, pupL.z, 2.0f, 2.0f, 0.6f, rotZ, 1.0f, 1.0f, 1.0f, false, rotY);
        drawBox(vp, pupR.x, pupR.y, pupR.z, 2.0f, 2.0f, 0.6f, rotZ, 1.0f, 1.0f, 1.0f, false, rotY);

        kmVec3 mouth = toWorld(0.0f, -5.5f, 16.8f);
        drawBox(vp, mouth.x, mouth.y, mouth.z, 13.0f, 4.0f, 1.0f, rotZ, 0.08f, 0.08f, 0.1f, false, rotY);
    }

    void drawPortalFrame(const kmMat4& vp, float cx, float cy, float cz, float h, float rotZ) {
        drawBox(vp, cx, cy + h * 0.45f, cz, 18.0f, 10.0f, 56.0f, rotZ, 0.9f, 0.3f, 1.0f, true);
        drawBox(vp, cx, cy - h * 0.45f, cz, 18.0f, 10.0f, 56.0f, rotZ, 0.9f, 0.3f, 1.0f, true);
        drawBox(vp, cx, cy, cz + 24.0f, 16.0f, h, 8.0f, rotZ, 0.75f, 0.2f, 0.95f, true);
        drawBox(vp, cx, cy, cz - 24.0f, 16.0f, h, 8.0f, rotZ, 0.75f, 0.2f, 0.95f, true);
}
    void drawPyramid(const kmMat4& vp, float cx, float cy, float cz, float sx, float sy, float sz, float rotZ, float r, float g, float b) {
        float hx = sx * 0.5f, hy = sy * 0.5f, hz = sz * 0.5f;
        kmVec3 pts[5] = { {-hx, -hy, -hz}, { hx, -hy, -hz}, { hx, -hy,  hz}, {-hx, -hy,  hz}, { 0.0f,  hy, 0.0f} };
        kmMat4 trans, rot, model, mvp;
        kmMat4Translation(&trans, cx, cy, cz);
        kmMat4RotationZ(&rot, CC_DEGREES_TO_RADIANS(-rotZ));
        kmMat4Multiply(&model, &trans, &rot);
        kmMat4Multiply(&mvp, &vp, &model);
        glUniformMatrix4fv(m_mvpLoc, 1, GL_FALSE, mvp.mat);

        const int idx[18] = { 3, 2, 4, 2, 1, 4, 1, 0, 4, 0, 3, 4, 0, 1, 2, 0, 2, 3 };
        const float shade[6] = { 1.15f, 0.9f, 0.65f, 0.85f, 0.5f, 0.5f };
        GLfloat verts[18 * 3], cols[18 * 4];
        for (int i = 0; i < 18; i++) {
            float s = shade[i / 3];
            kmVec3 p = pts[idx[i]];
            verts[i * 3] = p.x; verts[i * 3 + 1] = p.y; verts[i * 3 + 2] = p.z;
            cols[i * 4] = std::min(1.0f, r * s); cols[i * 4 + 1] = std::min(1.0f, g * s); cols[i * 4 + 2] = std::min(1.0f, b * s); cols[i * 4 + 3] = 1.0f;
        }
        glVertexAttribPointer(kCCVertexAttrib_Position, 3, GL_FLOAT, GL_FALSE, 0, verts);
        glVertexAttribPointer(kCCVertexAttrib_Color, 4, GL_FLOAT, GL_FALSE, 0, cols);
        glDrawArrays(GL_TRIANGLES, 0, 18);
    }

    void drawSlope(const kmMat4& vp, float cx, float cy, float cz, float sx, float sy, float sz, float rotZ, bool flipX, bool flipY, float r, float g, float b) {
        float hx = sx * 0.5f * (flipX ? -1.0f : 1.0f), hy = sy * 0.5f * (flipY ? -1.0f : 1.0f), hz = sz * 0.5f;
        kmVec3 pts[6] = { {-hx, -hy,  hz}, { hx, -hy,  hz}, { hx,  hy,  hz}, {-hx, -hy, -hz}, { hx, -hy, -hz}, { hx,  hy, -hz} };
        kmMat4 trans, rot, model, mvp;
        kmMat4Translation(&trans, cx, cy, cz);
        kmMat4RotationZ(&rot, CC_DEGREES_TO_RADIANS(-rotZ));
        kmMat4Multiply(&model, &trans, &rot);
        kmMat4Multiply(&mvp, &vp, &model);
        glUniformMatrix4fv(m_mvpLoc, 1, GL_FALSE, mvp.mat);

        const int idx[24] = { 0, 1, 2, 4, 3, 5, 0, 2, 5, 0, 5, 3, 0, 3, 4, 0, 4, 1, 1, 4, 5, 1, 5, 2 };
        const float shade[8] = { 1.15f, 0.65f, 1.35f, 1.35f, 0.5f, 0.5f, 0.9f, 0.9f };
        GLfloat verts[24 * 3], cols[24 * 4];
        for (int i = 0; i < 24; i++) {
            float s = shade[i / 3];
            kmVec3 p = pts[idx[i]];
            verts[i * 3] = p.x; verts[i * 3 + 1] = p.y; verts[i * 3 + 2] = p.z;
            cols[i * 4] = std::min(1.0f, r * s); cols[i * 4 + 1] = std::min(1.0f, g * s); cols[i * 4 + 2] = std::min(1.0f, b * s); cols[i * 4 + 3] = 1.0f;
        }
        glVertexAttribPointer(kCCVertexAttrib_Position, 3, GL_FLOAT, GL_FALSE, 0, verts);
        glVertexAttribPointer(kCCVertexAttrib_Color, 4, GL_FLOAT, GL_FALSE, 0, cols);
        glDrawArrays(GL_TRIANGLES, 0, 24);
    }

    void drawPlayerVehicle(const kmMat4& vp, PlayerObject* player, float r1, float g1, float b1, float r2, float g2, float b2, float winRotY) {
        CCPoint pPos = player->getPosition();
        float rot = player->getRotation();
        if (player->m_isShip) {
            drawBox(vp, pPos.x, pPos.y - 4.0f, 0.0f, 38.0f, 14.0f, 24.0f, rot, r1, g1, b1, true, winRotY);
            drawBox(vp, pPos.x + 2.0f, pPos.y + 6.0f, 0.0f, 18.0f, 12.0f, 18.0f, rot, r2, g2, b2, true, winRotY);
            drawBox(vp, pPos.x - 18.0f, pPos.y - 2.0f, 0.0f, 8.0f, 16.0f, 16.0f, rot, 1.0f, 0.45f, 0.1f, false, winRotY);
        } else if (player->m_isBird) {
            drawBox(vp, pPos.x, pPos.y - 5.0f, 0.0f, 36.0f, 10.0f, 36.0f, rot, r1, g1, b1, true, winRotY);
            drawPyramid(vp, pPos.x, pPos.y + 7.0f, 0.0f, 22.0f, 16.0f, 22.0f, rot, r2, g2, b2);
        } else if (player->m_isDart) {
            drawPyramid(vp, pPos.x, pPos.y, 0.0f, 22.0f, 32.0f, 22.0f, rot - 90.0f, r1, g1, b1);
        } else if (player->m_isBall || player->m_isSwing) {
            drawBox(vp, pPos.x, pPos.y, 0.0f, 24.0f, 24.0f, 24.0f, rot, r1, g1, b1, true, winRotY);
            drawBox(vp, pPos.x, pPos.y, 0.0f, 28.0f, 12.0f, 28.0f, rot + 45.0f, r2, g2, b2, false, winRotY);
        } else if (player->m_isRobot || player->m_isSpider) {
            drawBox(vp, pPos.x, pPos.y + 4.0f, 0.0f, 26.0f, 20.0f, 26.0f, rot, r1, g1, b1, true, winRotY);
            drawBox(vp, pPos.x - 8.0f, pPos.y - 10.0f, 8.0f, 8.0f, 10.0f, 8.0f, rot, r2, g2, b2, false, winRotY);
            drawBox(vp, pPos.x + 8.0f, pPos.y - 10.0f, -8.0f, 8.0f, 10.0f, 8.0f, rot, r2, g2, b2, false, winRotY);
        } else {
            drawDetailedCube(vp, pPos.x, pPos.y, 0.0f, rot, winRotY, r1, g1, b1, r2, g2, b2);
        }
    }

    void draw() override {
        if (!m_playLayer || !m_playLayer->m_player1 || !m_shader) return;
        m_playLayer->m_player1->setVisible(false);
        m_playLayer->m_player1->setOpacity(0);
        if (m_playLayer->m_player2) { m_playLayer->m_player2->setVisible(false); m_playLayer->m_player2->setOpacity(0); }
        if (m_playLayer->m_groundLayer) m_playLayer->m_groundLayer->setVisible(false);
        if (m_playLayer->m_groundLayer2) m_playLayer->m_groundLayer2->setVisible(false);

        m_winSpin = m_playLayer->m_hasCompletedLevel ? (m_winSpin + 4.0f) : 0.0f;
        CCSize winSize = CCDirector::sharedDirector()->getWinSize();
        CCPoint pPos = m_playLayer->m_player1->getPosition();

        kmMat4 proj, view, vp;
        kmMat4PerspectiveProjection(&proj, 55.0f, winSize.width / winSize.height, 15.0f, 2500.0f);
        kmVec3 eye = { pPos.x - 45.0f, pPos.y + 65.0f, 255.0f }, center = { pPos.x + 120.0f, pPos.y + 15.0f, 0.0f }, up = { 0.0f, 1.0f, 0.0f };
        kmMat4LookAt(&view, &eye, &center, &up);
        kmMat4Multiply(&vp, &proj, &view);

        glDisable(GL_BLEND);
        glEnable(GL_DEPTH_TEST);
        glDepthMask(GL_TRUE);
        glClear(GL_DEPTH_BUFFER_BIT);
        m_shader->use();
        ccGLEnableVertexAttribs(kCCVertexAttribFlag_Position | kCCVertexAttribFlag_Color);

        ccColor3B c1 = m_playLayer->m_player1->getColor(), c2 = m_playLayer->m_player1->getSecondColor();
        float r1 = std::max(0.2f, c1.r / 255.0f), g1 = std::max(0.2f, c1.g / 255.0f), b1 = std::max(0.2f, c1.b / 255.0f);
        float r2 = std::max(0.2f, c2.r / 255.0f), g2 = std::max(0.2f, c2.g / 255.0f), b2 = std::max(0.2f, c2.b / 255.0f);

        if (!m_playLayer->m_player1->m_isDead) drawPlayerVehicle(vp, m_playLayer->m_player1, r1, g1, b1, r2, g2, b2, m_winSpin);

        if (m_playLayer->m_objects) {
            for (auto gObj : CCArrayExt<GameObject*>(m_playLayer->m_objects)) {
                if (!gObj) continue;
                gObj->setVisible(false);
                CCPoint oPos = gObj->getPosition();
                if (std::abs(oPos.x - pPos.x) > 750.0f) continue;

                float w = std::max(10.0f, gObj->getContentSize().width * std::abs(gObj->getScaleX()));
                float h = std::max(10.0f, gObj->getContentSize().height * std::abs(gObj->getScaleY()));
                float rot = gObj->getRotation();

                if (gObj->m_objectType == GameObjectType::Hazard) {
                    drawPyramid(vp, oPos.x, oPos.y, 0.0f, w, h, 30.0f, rot, 0.95f, 0.2f, 0.25f);
                } else if (gObj->m_objectType == GameObjectType::Slope) {
                    drawSlope(vp, oPos.x, oPos.y, 0.0f, w, h, 45.0f, rot, gObj->getScaleX() < 0.0f, gObj->getScaleY() < 0.0f, 0.25f, 0.6f, 0.95f);
                } else if (gObj->m_objectType == GameObjectType::Solid) {
                    drawBox(vp, oPos.x, oPos.y, 0.0f, w, h, 45.0f, rot, 0.2f, 0.55f, 0.95f, true);
                    if (w >= 28.0f && h >= 28.0f) drawBox(vp, oPos.x, oPos.y, 0.0f, w * 0.62f, h * 0.62f, 48.0f, rot, 0.12f, 0.35f, 0.75f, false);
                } else if (gObj->m_objectType != GameObjectType::Decoration) {
                    if (h > 55.0f) drawPortalFrame(vp, oPos.x, oPos.y, 0.0f, h, rot);
                    else drawBox(vp, oPos.x, oPos.y, 0.0f, 18.0f, 18.0f, 18.0f, rot + 45.0f, 1.0f, 0.85f, 0.15f, true);
                }
            }
        }

        float startX = std::floor((pPos.x - 400.0f) / 120.0f) * 120.0f;
        for (int i = 0; i < 14; i++) {
            float bx = startX + i * 120.0f;
            bool alt = (static_cast<int>(bx / 120.0f) % 2 == 0);
            drawBox(vp, bx, 28.0f, 0.0f, 118.0f, 120.0f, 110.0f, 0.0f, alt ? 0.14f : 0.18f, alt ? 0.22f : 0.28f, alt ? 0.45f : 0.55f, true);
        }
        drawBox(vp, pPos.x + 250.0f, 89.2f, 0.0f, 1700.0f, 1.4f, 114.0f, 0.0f, 0.92f, 0.96f, 1.0f, false);

        glDisable(GL_DEPTH_TEST);
        glEnable(GL_BLEND);
        glLineWidth(1.0f);
        ccGLEnableVertexAttribs(kCCVertexAttribFlag_Position | kCCVertexAttribFlag_Color | kCCVertexAttribFlag_TexCoords);
        ccGLBindTexture2D(0);
    }
};

class $modify(MyPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) return false;
        auto layer3d = Layer3D::create(this);
        layer3d->setZOrder(1);
        this->addChild(layer3d);
        return true;
    }
};


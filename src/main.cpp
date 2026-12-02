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

    void drawBox(const kmMat4& vp, float cx, float cy, float cz, float sx, float sy, float sz, float rotZ, float r, float g, float b, bool withOutline = true) {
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
            4,5,6, 4,6,7,
            1,0,3, 1,3,2,
            3,7,6, 3,6,2,
            0,1,5, 0,5,4,
            1,2,6, 1,6,5,
            0,4,7, 0,7,3
        };

        const float shade[6] = { 1.15f, 0.65f, 1.3f, 0.5f, 0.9f, 0.85f };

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

        if (withOutline) {
            const int edges[24] = {
                0,1, 1,2, 2,3, 3,0,
                4,5, 5,6, 6,7, 7,4,
                0,4, 1,5, 2,6, 3,7
            };
            GLfloat lineVerts[24 * 3];
            GLfloat lineCols[24 * 4];
            for (int i = 0; i < 24; i++) {
                kmVec3 p = pts[edges[i]];
                lineVerts[i * 3 + 0] = p.x;
                lineVerts[i * 3 + 1] = p.y;
                lineVerts[i * 3 + 2] = p.z;
                lineCols[i * 4 + 0] = 1.0f;
                lineCols[i * 4 + 1] = 1.0f;
                lineCols[i * 4 + 2] = 1.0f;
                lineCols[i * 4 + 3] = 0.65f;
            }
            glLineWidth(2.0f);
            glVertexAttribPointer(kCCVertexAttrib_Position, 3, GL_FLOAT, GL_FALSE, 0, lineVerts);
            glVertexAttribPointer(kCCVertexAttrib_Color, 4, GL_FLOAT, GL_FALSE, 0, lineCols);
            glDrawArrays(GL_LINES, 0, 24);
        }
    }

    void drawPyramid(const kmMat4& vp, float cx, float cy, float cz, float sx, float sy, float sz, float rotZ, float r, float g, float b) {
        float hx = sx * 0.5f;
        float hy = sy * 0.5f;
        float hz = sz * 0.5f;

        kmVec3 pts[5] = {
            {-hx, -hy, -hz}, { hx, -hy, -hz}, { hx, -hy,  hz}, {-hx, -hy,  hz},
            { 0.0f,  hy, 0.0f}
        };

        kmMat4 trans, rot, model, mvp;
        kmMat4Translation(&trans, cx, cy, cz);
        kmMat4RotationZ(&rot, CC_DEGREES_TO_RADIANS(-rotZ));
        kmMat4Multiply(&model, &trans, &rot);
        kmMat4Multiply(&mvp, &vp, &model);

        glUniformMatrix4fv(m_mvpLoc, 1, GL_FALSE, mvp.mat);

        const int idx[18] = {
            3, 2, 4, 2, 1, 4, 1, 0, 4, 0, 3, 4,
            0, 1, 2, 0, 2, 3
        };
        const float shade[6] = { 1.15f, 0.9f, 0.65f, 0.85f, 0.5f, 0.5f };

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

    void drawSlope(const kmMat4& vp, float cx, float cy, float cz, float sx, float sy, float sz, float rotZ, bool flipX, bool flipY, float r, float g, float b) {
        float hx = sx * 0.5f * (flipX ? -1.0f : 1.0f);
        float hy = sy * 0.5f * (flipY ? -1.0f : 1.0f);
        float hz = sz * 0.5f;

        kmVec3 pts[6] = {
            {-hx, -hy,  hz}, { hx, -hy,  hz}, { hx,  hy,  hz},
            {-hx, -hy, -hz}, { hx, -hy, -hz}, { hx,  hy, -hz}
        };

        kmMat4 trans, rot, model, mvp;
        kmMat4Translation(&trans, cx, cy, cz);
        kmMat4RotationZ(&rot, CC_DEGREES_TO_RADIANS(-rotZ));
        kmMat4Multiply(&model, &trans, &rot);
        kmMat4Multiply(&mvp, &vp, &model);

        glUniformMatrix4fv(m_mvpLoc, 1, GL_FALSE, mvp.mat);

        const int idx[24] = {
            0, 1, 2,
            4, 3, 5,
            0, 2, 5, 0, 5, 3,
            0, 3, 4, 0, 4, 1,
            1, 4, 5, 1, 5, 2
        };
        const float shade[8] = { 1.15f, 0.65f, 1.35f, 1.35f, 0.5f, 0.5f, 0.9f, 0.9f };

        GLfloat verts[24 * 3];
        GLfloat cols[24 * 4];
        for (int i = 0; i < 24; i++) {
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
        glDrawArrays(GL_TRIANGLES, 0, 24);
    }

    void drawPlayerVehicle(const kmMat4& vp, PlayerObject* player, float pr, float pg, float pb) {
        CCPoint pPos = player->getPosition();
        float rot = player->getRotation();

        if (player->m_isShip) {
            drawBox(vp, pPos.x, pPos.y - 4.0f, 0.0f, 38.0f, 14.0f, 24.0f, rot, pr, pg, pb, true);
            drawBox(vp, pPos.x + 2.0f, pPos.y + 6.0f, 0.0f, 18.0f, 12.0f, 18.0f, rot, 0.85f, 0.95f, 1.0f, true);
            drawBox(vp, pPos.x - 18.0f, pPos.y - 2.0f, 0.0f, 8.0f, 16.0f, 16.0f, rot, 1.0f, 0.45f, 0.1f, false);
        } else if (player->m_isBird) {
            drawBox(vp, pPos.x, pPos.y - 5.0f, 0.0f, 36.0f, 10.0f, 36.0f, rot, pr, pg, pb, true);
            drawPyramid(vp, pPos.x, pPos.y + 7.0f, 0.0f, 22.0f, 16.0f, 22.0f, rot, 0.6f, 0.9f, 1.0f);
        } else if (player->m_isDart) {
            drawPyramid(vp, pPos.x, pPos.y, 0.0f, 22.0f, 32.0f, 22.0f, rot - 90.0f, pr, pg, pb);
        } else if (player->m_isBall || player->m_isSwing) {
            drawBox(vp, pPos.x, pPos.y, 0.0f, 24.0f, 24.0f, 24.0f, rot, pr, pg, pb, true);
            drawBox(vp, pPos.x, pPos.y, 0.0f, 28.0f, 12.0f, 28.0f, rot + 45.0f, 1.0f, 1.0f, 1.0f, false);
        } else if (player->m_isRobot || player->m_isSpider) {
            drawBox(vp, pPos.x, pPos.y + 4.0f, 0.0f, 26.0f, 20.0f, 26.0f, rot, pr, pg, pb, true);
            drawBox(vp, pPos.x - 8.0f, pPos.y - 10.0f, 8.0f, 8.0f, 10.0f, 8.0f, rot, 0.8f, 0.8f, 0.8f, false);
            drawBox(vp, pPos.x + 8.0f, pPos.y - 10.0f, -8.0f, 8.0f, 10.0f, 8.0f, rot, 0.8f, 0.8f, 0.8f, false);
        } else {
            drawBox(vp, pPos.x, pPos.y, 0.0f, 30.0f, 30.0f, 30.0f, rot, pr, pg, pb, true);
        }
    }

    void draw() override {
        if (!m_playLayer || !m_playLayer->m_player1 || !m_shader) return;

        m_playLayer->m_player1->setVisible(false);
        if (m_playLayer->m_groundLayer) m_playLayer->m_groundLayer->setVisible(false);
        if (m_playLayer->m_groundLayer2) m_playLayer->m_groundLayer2->setVisible(false);

        CCSize winSize = CCDirector::sharedDirector()->getWinSize();
        float aspect = winSize.width / winSize.height;
        CCPoint pPos = m_playLayer->m_player1->getPosition();

        kmMat4 proj, view, vp;
        kmMat4PerspectiveProjection(&proj, 55.0f, aspect, 1.0f, 2500.0f);

        kmVec3 eye = { pPos.x - 45.0f, pPos.y + 65.0f, 255.0f };
        kmVec3 center = { pPos.x + 120.0f, pPos.y + 15.0f, 0.0f };
kmVec3 up = { 0.0f, 1.0f, 0.0f };
kmMat4LookAt(&view, &eye, &center, &up);
kmMat4Multiply(&vp, &proj, &view);
glEnable(GL_DEPTH_TEST);
glClear(GL_DEPTH_BUFFER_BIT);
m_shader->use();
ccGLEnableVertexAttribs(kCCVertexAttribFlag_Position | kCCVertexAttribFlag_Color);
ccColor3B pCol = m_playLayer->m_player1->getColor();
float pr = std::max(0.25f, pCol.r / 255.0f);
float pg = std::max(0.25f, pCol.g / 255.0f);
float pb = std::max(0.25f, pCol.b / 255.0f);
drawPlayerVehicle(vp, m_playLayer->m_player1, pr, pg, pb);
if (m_playLayer->m_objects) {
for (auto gObj : CCArrayExt<GameObject*>(m_playLayer->m_objects)) {
if (!gObj) continue;
gObj->setVisible(false);
CCPoint oPos = gObj->getPosition();
if (std::abs(oPos.x - pPos.x) > 750.0f) continue;
float w = std::max(10.0f, gObj->getContentSize().width * std::abs(gObj->getScaleX()));
float h = std::max(10.0f, gObj->getContentSize().height * std::abs(gObj->getScaleY()));
float rot = gObj->getRotation();
bool flipX = gObj->getScaleX() < 0.0f;
bool flipY = gObj->getScaleY() < 0.0f;
if (gObj->m_objectType == GameObjectType::Hazard) {
drawPyramid(vp, oPos.x, oPos.y, 0.0f, w, h, 30.0f, rot, 0.95f, 0.2f, 0.25f);
} else if (gObj->m_objectType == GameObjectType::Slope) {
drawSlope(vp, oPos.x, oPos.y, 0.0f, w, h, 45.0f, rot, flipX, flipY, 0.25f, 0.6f, 0.95f);
} else if (gObj->m_objectType == GameObjectType::Solid) {
drawBox(vp, oPos.x, oPos.y, 0.0f, w, h, 45.0f, rot, 0.2f, 0.55f, 0.95f, true);
} else if (gObj->m_objectType == GameObjectType::Portal) {
drawBox(vp, oPos.x, oPos.y, 0.0f, 16.0f, 75.0f, 55.0f, rot, 0.85f, 0.25f, 0.95f, true);
} else if (gObj->m_objectType == GameObjectType::Collectible) {
drawBox(vp, oPos.x, oPos.y, 0.0f, 22.0f, 22.0f, 8.0f, rot, 1.0f, 0.8f, 0.1f, true);
} else if (gObj->m_objectType != GameObjectType::Decoration) {
// Orbes, pads y cualquier objeto interactivo nuevo de 2.2
drawBox(vp, oPos.x, oPos.y, 0.0f, 18.0f, 18.0f, 18.0f, rot + 45.0f, 1.0f, 0.85f, 0.15f, true);
}
}
}
drawBox(vp, pPos.x + 250.0f, -60.0f, 0.0f, 1600.0f, 120.0f, 110.0f, 0.0f, 0.14f, 0.22f, 0.45f, false);
drawBox(vp, pPos.x + 250.0f, -0.5f, 0.0f, 1600.0f, 1.5f, 111.0f, 0.0f, 0.9f, 0.95f, 1.0f, false);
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
auto layer3d = Layer3D::create(this);
layer3d->setZOrder(1);
this->addChild(layer3d);
return true;
}
};

#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

class $modify(MyPlayLayer, PlayLayer) {
    void update(float dt) {
        PlayLayer::update(dt);

        if (!this->m_objectLayer || !this->m_player1) return;

        CCPoint playerPos = this->m_player1->getPosition();

        // Damos profundidad en Z al jugador
        this->m_player1->setVertexZ(25.0f);

        if (auto camera = this->m_objectLayer->getCamera()) {
            float targetX = playerPos.x + 120.0f;
            float targetY = playerPos.y + 30.0f;
            float targetZ = 0.0f;

            camera->setCenterXYZ(targetX, targetY, targetZ);
            camera->setEyeXYZ(targetX - 180.0f, targetY + 90.0f, 220.0f);
        }
    }
};

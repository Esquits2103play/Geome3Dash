#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

class $modify(MyPlayLayer, PlayLayer) {
    void visit() {
        if (this->m_objectLayer && this->m_player1) {
            CCPoint playerPos = this->m_player1->getPosition();

            // Damos profundidad en Z al jugador
            this->m_player1->setVertexZ(25.0f);

            if (auto camera = this->m_objectLayer->getCamera()) {
                float targetX = playerPos.x + 100.0f;
                float targetY = playerPos.y + 20.0f;

                camera->setCenterXYZ(targetX, targetY, 0.0f);
                camera->setEyeXYZ(targetX - 160.0f, targetY + 110.0f, 180.0f);
            }
        }

        PlayLayer::visit();
    }
};

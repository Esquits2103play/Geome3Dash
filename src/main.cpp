#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

class $modify(MyPlayLayer, PlayLayer) {
    void postUpdate(float dt) {
        PlayLayer::postUpdate(dt);

        if (!this->m_objectLayer || !this->m_player1) return;

        // Posición actual del jugador dentro de la capa de objetos
        CCPoint playerPos = this->m_player1->getPosition();

        // Damos volumen en profundidad (eje Z) al jugador y bloques visibles
        this->m_player1->setPositionZ(25.0f);

        if (auto camera = this->m_objectLayer->getCamera()) {
            // El centro de mirada apunta justo delante del jugador
            float targetX = playerPos.x + 120.0f;
            float targetY = playerPos.y + 30.0f;
            float targetZ = 0.0f;

            // El ojo de la cámara va detrás, un poco arriba y con distancia Z
            camera->setCenterXYZ(targetX, targetY, targetZ);
            camera->setEyeXYZ(targetX - 180.0f, targetY + 90.0f, 220.0f);
        }
    }
};

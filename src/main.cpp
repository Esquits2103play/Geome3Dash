#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

class $modify(MyPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool dontCreateObjects) {
        if (!PlayLayer::init(level, dontCreateObjects)) {
            return false;
        }

        // Activamos la proyección 3D real en el motor de Cocos2d-x
        CCDirector::sharedDirector()->setProjection(kCCDirectorProjection3D);

        return true;
    }

    void onExit() {
        // Restauramos 2D al salir del nivel para no deformar los menús
        CCDirector::sharedDirector()->setProjection(kCCDirectorProjection2D);
        PlayLayer::onExit();
    }

    void visit() {
        if (this->m_objectLayer && this->m_player1) {
            // Inclinamos la capa de objetos en 3D (eje X y eje Y)
            this->m_objectLayer->setRotationX(-28.0f);
            this->m_objectLayer->setRotationY(18.0f);

            // Elevamos al jugador en Z para darle relieve
            this->m_player1->setVertexZ(30.0f);
        }

        PlayLayer::visit();
    }
};

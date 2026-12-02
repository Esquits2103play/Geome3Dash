#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

class $modify(MyPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) {
            return false;
        }

        if (this->m_objectLayer) {
            this->m_objectLayer->setRotation3D(CCVertex3F(-25.0f, 15.0f, 0.0f));
        }

        return true;
    }
};

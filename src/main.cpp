#include <Geode/Geode.hpp>
#include <Geode/modify/PlayLayer.hpp>

using namespace geode::prelude;

class $modify(MyPlayLayer, PlayLayer) {
    bool init(GJGameLevel* level, bool useReplay, bool dontCreateObjects) {
        if (!PlayLayer::init(level, useReplay, dontCreateObjects)) {
            return false;
        }

        if (this->m_objectLayer) {
            if (auto camera = this->m_objectLayer->getCamera()) {
                float eyeX, eyeY, eyeZ;
                camera->getEyeXYZ(&eyeX, &eyeY, &eyeZ);
                camera->setEyeXYZ(eyeX - 180.0f, eyeY - 120.0f, eyeZ + 150.0f);
            }
        }

        return true;
    }
};


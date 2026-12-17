//
// Created by Fernando Serrano Carpena on 16/12/2026.
//

#pragma once

#include <bg2e/scene/Component.hpp>
#include <bg2e/plugin/ComponentRegistrar.hpp>

namespace bg2e_sdk_example {

using bg2e::scene::Node;

class LightTrigger final : public bg2e::scene::Component {
public:
    BG2E_COMPONENT_TYPE_NAME("bg2e_sdk_example.LightTrigger")

    std::string target() const { return _target; }
    void setTarget(const std::string value) { _target = value; }

    float intensity() const { return _intensity; }
    void setIntensity(float i) { _intensity = i; }

    std::shared_ptr<Component> clone() const override;
    std::shared_ptr<bg2e::json::JsonNode> serialize(const std::filesystem::path& path) override;
    std::shared_ptr<bg2e::json::JsonNode> serializeReferences(const std::filesystem::path& path) override;
    void deserialize(std::shared_ptr<bg2e::json::JsonNode> data, const std::filesystem::path&) override;

    void simulationStarted() override;
    void onTriggerEnter(std::weak_ptr<Node> thisNode, std::weak_ptr<Node> otherNode) override;
    void onTriggerExit(std::weak_ptr<Node> thisNode, std::weak_ptr<Node> otherNode) override;

protected:
    std::string _target;
    float _intensity = 30.0f;

    void switchLight(bool on);
};

void registerLightTrigger(bg2e::plugin::ComponentRegistrar& registrar);

}

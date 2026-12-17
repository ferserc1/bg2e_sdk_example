//
// Created by Fernando Serrano Carpena on 17/12/2026.
//
#pragma once

#include <bg2e/scene/Component.hpp>
#include <bg2e/plugin/ComponentRegistrar.hpp>
#include <bg2e/math/glm.hpp>

#include <filesystem>
#include <memory>
#include <vector>

namespace bg2e_sdk_example {

class AxisMotion final : public bg2e::scene::Component {
public:
    BG2E_COMPONENT_TYPE_NAME("bg2e_sdk_example.AxisMotion")

    enum class Axis { X = 0, Y = 1, Z = 2 };

    Axis axis() const
    {
        return _axis;
    }

    void setAxis(Axis axis)
    {
        _axis = axis;
    }

    float angularSpeed() const
    {
        return _angularSpeed;
    }

    void setAngularSpeed(float a)
    {
        _angularSpeed = a;
    }

    float frequency() const
    {
        return _frequency;
    }

    void setFrequency(float f)
    {
        _frequency = f;
    }

    float amplitude() const
    {
        return _amplitude;
    }

    void setAmplitude(float a)
    {
        _amplitude = a;
    }

    bool preview() const
    {
        return _preview;
    }

    void setPreview(bool value)
    {
        _preview = value;
    }

    std::shared_ptr<Component> clone() const override;
    std::shared_ptr<bg2e::json::JsonNode> serialize(const std::filesystem::path& path) override;
    std::shared_ptr<bg2e::json::JsonNode> serializeReferences(const std::filesystem::path& path) override;
    void deserialize(
        std::shared_ptr<bg2e::json::JsonNode> data,
        const std::filesystem::path&
    ) override;

    void collectDependencyIssues(
        const bg2e::scene::ComponentValidationContext& context,
        std::vector<bg2e::scene::ComponentIssue>& issues
    ) const override;

    void update(float delta) override;

    void simulationStarted() override;
    void simulationUpdate(float delta) override;
    void simulationStopped() noexcept override;

protected:
    void willRemoveFromNode(bg2e::scene::Node*) override;

private:
    Axis _axis;
    float _angularSpeed = 90.0f;
    float _frequency = 1.0f;
    float _amplitude = 0.5f;
    float _preview = false;

    std::weak_ptr<Component> _target;
    glm::mat4 _base{ 1.0f };
    float _angle = 0.0f;
    float _phase = 0.0f;

    void restore() noexcept;
    void advance(float delta);
};

void registerAxisMotion(bg2e::plugin::ComponentRegistrar& registrar);

}

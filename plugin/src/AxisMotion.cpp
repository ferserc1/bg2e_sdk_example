//
// Created by Fernando Serrano Carpena on 17/12/2026.
//

#include <AxisMotion.hpp>
#include <bg2e/json/NodeReader.hpp>
#include <bg2e/reflection/Builder.hpp>
#include <bg2e/scene/Node.hpp>
#include <bg2e/scene/Scene.hpp>
#include <bg2e/scene/TransformComponent.hpp>
#include <algorithm>
#include <cmath>
#include <numbers>

namespace bg2e_sdk_example {

std::shared_ptr<bg2e::scene::Component> AxisMotion::clone() const
{
    auto copy = std::make_shared<AxisMotion>();
    copy->_axis = _axis;
    copy->_angularSpeed = _angularSpeed;
    copy->_frequency = _frequency;
    copy->_amplitude = _amplitude;
    copy->_preview = _preview;
    copy->setPriority(priority());
    copy->setIgnoreSerialization(ignoreSerialization());
    return copy;
}

std::shared_ptr<bg2e::json::JsonNode> AxisMotion::serialize(const std::filesystem::path& path)
{
    using bg2e::json::JSON;
    auto data = Component::serialize(path);
    auto& fields = data->objectValue();
    fields["axis"] = JSON(static_cast<int>(_axis));
    fields["angularSpeed"] = JSON(_angularSpeed);
    fields["frequency"] = JSON(_frequency);
    fields["amplitude"] = JSON(_amplitude);
    fields["preview"] = JSON(_preview);
    return data;
}

std::shared_ptr<bg2e::json::JsonNode> AxisMotion::serializeReferences(const std::filesystem::path& path)
{
    return serialize(path);
}

void AxisMotion::deserialize(
    std::shared_ptr<bg2e::json::JsonNode> data,
    const std::filesystem::path&
)
{
    deserializeCommon(data);
    bg2e::json::ObjectReader reader(data);
    setAxis(static_cast<Axis>(reader.getInteger<int>("axis").value_or(1)));
    setAngularSpeed(reader.getNumber("angularSpeed").value_or(90.0f));
    setFrequency(reader.getNumber("frequency").value_or(1.0f));
    setAmplitude(reader.getNumber("amplitude").value_or(0.5f));
    setPreview(reader.getBool("preview").value_or(false));
}

void AxisMotion::collectDependencyIssues(
    const bg2e::scene::ComponentValidationContext& context,
    std::vector<bg2e::scene::ComponentIssue>& issues
) const
{
    for (const auto& component : context.node.orderedComponents())
    {
        if (dynamic_cast<const bg2e::scene::TransformComponent*>(component.get()))
        {
            return;
        }
    }

    issues.push_back({ "bg2e_sdk_example.axisMotion.transformMissing",
        bg2e::scene::ComponentIssueSeverity::Error,
        "Axis Motion needs a local pose to animate.",
        "Add a Transform to this node.", {}
    });
}

void AxisMotion::update(float delta)
{
    auto * current = scene();
    if (current && current->isSimulating())
    {
        return;
    }

    if (_preview)
    {
        advance(delta);
    }
    else
    {
        restore();
    }
}

void AxisMotion::simulationStarted()
{
    restore();
}

void AxisMotion::simulationUpdate(float delta)
{
    advance(delta);
}

void AxisMotion::simulationStopped() noexcept
{
    restore();
}

void AxisMotion::willRemoveFromNode(bg2e::scene::Node*)
{
    restore();
}

void AxisMotion::restore() noexcept
{
    if (auto target = _target.lock())
    {
        if (ownerNode() && target->ownerNode() == ownerNode())
        {
            auto* transform = static_cast<bg2e::scene::TransformComponent*>(target.get());
            transform->setMatrix(_base);
        }
    }
    _target.reset();
}

void AxisMotion::advance(float delta)
{
    auto* node = ownerNode();
    auto * transform = node ? node->transform() : nullptr;
    if (!transform)
    {
        _target.reset();
        return;
    }

    if (_target.lock().get() != transform)
    {
        _target = transform->weak_from_this();
        _base = transform->matrix();
        _angle = 0.0f;
        _phase = 0.0f;
    }

    constexpr float turn = 2.0f * std::numbers::pi_v<float>;
    _angle = std::fmod(_angle + glm::radians(_angularSpeed) * delta, turn);
    _phase = std::fmod(_phase + turn * _frequency * delta, turn);

    glm::vec3 direction(0.0f);
    direction[static_cast<int>(_axis)] = 1.0f;
    auto linear = _base;
    linear[3] = glm::vec4(0, 0, 0, 1);
    auto pose = glm::rotate(glm::mat4(1.0f), _angle, direction) * linear;
    const auto offset = direction * (_amplitude * std::sin(_phase));
    pose[3] = _base[3] + glm::vec4(offset, 0.0f);
    transform->setMatrix(pose);
}

void registerAxisMotion(bg2e::plugin::ComponentRegistrar& registrar)
{
    using T = AxisMotion;
    bg2e::reflection::TypeInfoBuilder<T> type(T::staticTypeName());
    type.displayName("Axis Motion");
    type.property("axis", &T::axis, &T::setAxis)
        .displayName("Axis")
        .enumValue("X", T::Axis::X)
        .enumValue("Y", T::Axis::Y)
        .enumValue("Z", T::Axis::Z);

    type.property("angularSpeed", &T::angularSpeed, &T::setAngularSpeed)
        .displayName("Angular Speed");

    type.property("frequency", &T::frequency, &T::setFrequency)
        .displayName("Frequency");

    type.property("amplitude", &T::amplitude, &T::setAmplitude)
        .displayName("Amplitude");

    type.property("preview", &T::preview, &T::setPreview)
        .displayName("Preview");

    registrar.registerEditableComponent<T>(type.build());
}

}
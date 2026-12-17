//
// Created by Fernando Serrano Carpena on 16/12/2026.
//

#include <LightTrigger.hpp>
#include <bg2e/reflection/Builder.hpp>
#include <bg2e/scene/Scene.hpp>

namespace bg2e_sdk_example
{

std::shared_ptr<bg2e::scene::Component> LightTrigger::clone() const
{
    auto copy = std::make_shared<LightTrigger>();
    copy->_target = _target;
    copy->_intensity = _intensity;
    copy->setPriority(priority());
    copy->setIgnoreSerialization(ignoreSerialization());
    return copy;
}

std::shared_ptr<bg2e::json::JsonNode> LightTrigger::serialize(const std::filesystem::path& path)
{
    auto data = Component::serialize(path);
    data->objectValue()["target"] = bg2e::json::JSON(_target);
    data->objectValue()["intensity"] = bg2e::json::JSON(_intensity);
    return data;
}

std::shared_ptr<bg2e::json::JsonNode> LightTrigger::serializeReferences(const std::filesystem::path& path)
{
    return serialize(path);
}

void LightTrigger::deserialize(std::shared_ptr<bg2e::json::JsonNode> data, const std::filesystem::path&)
{
    deserializeCommon(data);
    bg2e::json::ObjectReader reader(data);
    setTarget(reader.getString("target").value_or(_target));
    setIntensity(reader.getNumber("intensity").value_or(_intensity));
}

void LightTrigger::simulationStarted()
{
    switchLight(false);
}

void LightTrigger::onTriggerEnter([[maybe_unused]] std::weak_ptr<Node> thisNode, std::weak_ptr<Node> otherNode)
{
    switchLight(true);
}

void LightTrigger::onTriggerExit([[maybe_unused]] std::weak_ptr<Node> thisNode, std::weak_ptr<Node> otherNode)
{
    switchLight(false);
}

void LightTrigger::switchLight(bool on)
{
    auto * currentScene = scene();
    auto * lightNode = currentScene ? currentScene->findTarget(_target) : nullptr;
    if (lightNode && lightNode->light())
    {
        lightNode->light()->light().setIntensity(on ? _intensity : 0.0f);
    }
}

void registerLightTrigger(bg2e::plugin::ComponentRegistrar& registrar)
{
    bg2e::reflection::TypeInfoBuilder<LightTrigger> type(LightTrigger::staticTypeName());
    type.displayName("Light Trigger");
    type.property("target", &LightTrigger::target, &LightTrigger::setTarget);
    type.property("intensity", &LightTrigger::intensity, &LightTrigger::setIntensity);

    registrar.registerEditableComponent<LightTrigger>(type.build());
}

}

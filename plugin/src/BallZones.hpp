//
// Created by Fernando Serrano Carpena on 17/12/2026.
//

#pragma once

#include <bg2e/json/NodeReader.hpp>
#include <bg2e/plugin/ComponentRegistrar.hpp>
#include <bg2e/reflection/Builder.hpp>
#include <bg2e/scene/ColliderComponent.hpp>
#include <bg2e/scene/FirstPersonControllerComponent.hpp>
#include <bg2e/scene/Node.hpp>
#include <bg2e/scene/PhysicsDomainComponent.hpp>
#include <bg2e/scene/RigidBodyComponent.hpp>
#include <bg2e/scene/Scene.hpp>

#include <memory>
#include <string>

namespace bg2e_sdk_example {

using bg2e::scene::Node;
using BallJson = std::shared_ptr<bg2e::json::JsonNode>;


class BallLauncher final : public bg2e::scene::Component {
public:
    BG2E_COMPONENT_TYPE_NAME("bg2e_sdk_example.BallLauncher")

    std::string target() const { return _target; }
    void setTarget(std::string value) { _target = std::move(value); }
    float initialSpeed() const { return _initialSpeed; }
    void setInitialSpeed(float s)
    {
        if (std::isfinite(s) && s >= 0.0f)
        {
            _initialSpeed = s;
        }
    }

    std::shared_ptr<Node> activeBall()
    {
        if (_ball && _ball->parent() && _ball->scene() == scene())
        {
            return _ball;
        }
        return {};
    }

    std::shared_ptr<Component> clone() const override;
    BallJson serialize(const std::filesystem::path& path) override;
    BallJson serializeReferences(const std::filesystem::path& path) override;
    void deserialize(BallJson data, const std::filesystem::path&) override;

    void simulationStarted() override;
    void simulationStopped() noexcept override;

    void onTriggerEnter(std::weak_ptr<Node>, std::weak_ptr<Node> peer) override;

protected:
    std::string _target = "";
    float _initialSpeed = 5.0f;
    std::shared_ptr<Node> _ball;

    static bool fitBallCollider(
        const bg2e::scene::DrawableRenderComponent& visual,
        bg2e::scene::ColliderComponent& collider
    );
};

class BallRemoval final : public bg2e::scene::Component {
public:
    BG2E_COMPONENT_TYPE_NAME("bg2e_sdk_example.BallRemoval")

    std::string launcher() const;
    void setLauncher(std::string value);

    float despawnDelay() const { return _despawnDelay; }
    void setDespawnDelay(float d) { _despawnDelay = d; }

    std::shared_ptr<Component> clone() const override;
    BallJson serialize(const std::filesystem::path& path) override;
    BallJson serializeReferences(const std::filesystem::path& path) override;
    void deserialize(BallJson data, const std::filesystem::path&) override;

    void onTriggerEnter(std::weak_ptr<Node>, std::weak_ptr<Node> peer) override;
    void simulationUpdate(float delta) override;
    void simulationStopped() noexcept override;

private:
    std::string _launcher;
    float _despawnDelay = 5.0f;
    std::weak_ptr<Node> _targetBall;
    float _remaining = 0.0f;
};

void registerBallZones(bg2e::plugin::ComponentRegistrar& registrar);

}
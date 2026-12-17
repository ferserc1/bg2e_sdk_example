//
// Created by Fernando Serrano Carpena on 17/12/2026.
//

#include <BallZones.hpp>
#include <bg2e/base/Log.hpp>
#include <bg2e/scene/BoundingBox.hpp>
#include <bg2e/scene/CharacterControllerComponent.hpp>

#include <cmath>
#include <filesystem>
#include <iostream>
#include <random>
#include <stdexcept>
#include <utility>

namespace bg2e_sdk_example
{


bool ballZonePlayer(const std::weak_ptr<Node>& peer)
{
    auto node = peer.lock();
    return node && node->getComponent<bg2e::scene::FirstPersonControllerComponent>() != nullptr;
}


std::shared_ptr<bg2e::scene::Component> BallLauncher::clone() const
{
    auto copy = std::make_shared<BallLauncher>();
    copy->setTarget(_target);
    copy->setInitialSpeed(_initialSpeed);
    copy->setPriority(priority());
    copy->setIgnoreSerialization(ignoreSerialization());
    return copy;
}

BallJson BallLauncher::serialize(const std::filesystem::path& path)
{
    auto data = Component::serialize(path);
    data->objectValue()["target"] = bg2e::json::JSON(_target);
    data->objectValue()["initialSpeed"] = bg2e::json::JSON(_initialSpeed);
    return data;
}

BallJson BallLauncher::serializeReferences(const std::filesystem::path& path)
{
    return serialize(path);
}

void BallLauncher::deserialize(BallJson data, const std::filesystem::path&)
{
    deserializeCommon(data);
    bg2e::json::ObjectReader reader(data);
    setTarget(reader.getString("target").value_or(""));
    setInitialSpeed(reader.getNumber("initialSpeed").value_or(5.0f));
}

void BallLauncher::simulationStarted()
{
    auto * marker = scene()->findTarget(_target);
    if (!marker || !marker->physicsDomain())
    {
        bg2e_log_error << "Ball Launcher: set Launch target ID to a node inside the physics domain" << bg2e_log_end;
        return;
    }

    std::shared_ptr<Component> visual;
    for (const auto& child : marker->children())
    {
        if (child->name() == "Ball visual" && child->enabled())
        {
            if (auto* drawable = child->drawableRender(); drawable && drawable->resourcesLoaded())
            {
                try
                {
                    visual = drawable->clone();
                }
                catch (const std::exception& error)
                {
                    bg2e_log_error << "Ball Launcher: cannot copy Ball visual" << bg2e_log_end;
                    return;
                }
            }
            break;
        }
    }
    auto rendered = std::dynamic_pointer_cast<bg2e::scene::DrawableRenderComponent>(visual);
    if (!rendered || !rendered->resourcesLoaded())
    {
        bg2e_log_error << "Ball launcher: add and enable sphere named 'Ball visual' under "
            << marker->name() << " and check its drawable is loaded" << bg2e_log_end;
        return;
    }

    auto ball = std::make_shared<Node>("Projectile Ball");
    ball->addComponent(new bg2e::scene::TransformComponent());
    ball->addComponent(std::move(visual));

    auto shape = std::make_shared<bg2e::scene::ColliderComponent>();
    if (!fitBallCollider(*rendered, *shape))
    {
        bg2e_log_error << "Ball launcher: Ball visual needs visible geometry with finite, nonzero bounds" << bg2e_log_end;
    }
    ball->addComponent(shape);

    auto body = std::make_shared<bg2e::scene::RigidBodyComponent>();
    auto dynamics = body->settings();
    auto player = scene()->activePlayer();
    auto playerController = player ? player->ownerNode()->getComponent<bg2e::scene::CharacterControllerComponent>() : nullptr;
    if (playerController)
    {
        // Prevents the ball to activate other triggers that are supposed to be activated only by the player
        auto playerMask = playerController->settings().triggerMask;
        dynamics.triggerMask = ~playerMask;
    }

    dynamics.mode = bg2e::scene::RigidBodyComponent::Mode::Dynamic;
    body->setSettings(dynamics);
    ball->addComponent(body);
    _ball = std::move(ball);
}

void BallLauncher::simulationStopped() noexcept
{
    _ball.reset();
}

void BallLauncher::onTriggerEnter(std::weak_ptr<Node>, std::weak_ptr<Node> peer)
{
    if (!ballZonePlayer(peer) || !_ball || _ball->parent())
    {
        return;
    }

    auto * current = scene();
    auto * marker = current ? current->findTarget(_target) : nullptr;
    auto * domain = marker ? marker->physicsDomain() : nullptr;
    if (!domain)
    {
        bg2e_log_error << "Ball launcher: launch target is missing or outside its domain" << bg2e_log_end;
        return;
    }

    _ball->transform()->setTranslation(domain->relativePosition(marker));
    auto * body = _ball->rigidBody();
    auto settings = body->settings();
    static thread_local std::mt19937 generator{std::random_device{}()};
    std::uniform_real_distribution<float> offset(-0.1f, 0.1f);
    const glm::vec3 direction{offset(generator), 1.0f + offset(generator), 0.0f};
    settings.linearVelocity = glm::normalize(direction) * _initialSpeed;
    body->setSettings(settings);

    domain->ownerNode()->spawn(_ball, [](Node * attached)
    {
        bg2e_log_info << "Spawned " << attached->name() << bg2e_log_end;
    });
}

bool BallLauncher::fitBallCollider(
    const bg2e::scene::DrawableRenderComponent& visual,
    bg2e::scene::ColliderComponent& collider
)
{
    const bg2e::scene::BoundingBox bounds(visual.ownerNode());
    if (!bounds.isValid())
    {
        return false;
    }

    const auto half = bounds.halfSize();
    const auto center = bounds.center();
    const float radius = std::max({ half.x, half.y, half.z });
    if (!std::isfinite(radius) || radius <= 0.0f ||
        !std::isfinite(center.x) || !std::isfinite(center.y) || !std::isfinite(center.z))
    {
        return false;
    }

    auto geometry = collider.settings();
    geometry.kind = bg2e::scene::ColliderComponent::Kind::Sphere;
    geometry.radius = radius;
    geometry.offset = center;
    collider.setSettings(geometry);
    return true;
}


std::string BallRemoval::launcher() const
{
    return _launcher;
}

void BallRemoval::setLauncher(std::string value)
{
    _launcher = std::move(value);
}

std::shared_ptr<bg2e::scene::Component> BallRemoval::clone() const
{
    auto copy = std::make_shared<BallRemoval>();
    copy->setLauncher(_launcher);
    copy->setDespawnDelay(_despawnDelay);
    copy->setPriority(priority());
    copy->setIgnoreSerialization(ignoreSerialization());
    return copy;
}

BallJson BallRemoval::serialize(const std::filesystem::path& path)
{
    auto data = Component::serialize(path);
    data->objectValue()["launcher"] = bg2e::json::JSON(_launcher);
    data->objectValue()["despawnDelay"] = bg2e::json::JSON(_despawnDelay);
    return data;
}

BallJson BallRemoval::serializeReferences(const std::filesystem::path& path)
{
    return serialize(path);
}

void BallRemoval::deserialize(BallJson data, const std::filesystem::path&)
{
    deserializeCommon(data);
    bg2e::json::ObjectReader reader(data);
    setLauncher(reader.getString("launcher").value_or(""));
    setDespawnDelay(reader.getNumber("despawnDelay").value_or(5.0f));
}

void BallRemoval::onTriggerEnter(std::weak_ptr<Node>, std::weak_ptr<Node> peer)
{
    if (!ballZonePlayer(peer) || !_targetBall.expired())
    {
        return;
    }
    auto* current = scene();
    auto* node = current ? current->findTarget(_launcher) : nullptr;
    auto* source = node ? node->getComponent<BallLauncher>() : nullptr;
    if (!source)
    {
        bg2e_log_error << "Ball Removal: set Launcher node ID to a node with Ball Launcher. ID: "
                       << _launcher << bg2e_log_end;
        return;
    }
    if (auto ball = source->activeBall())
    {
        _targetBall = ball;
        _remaining = _despawnDelay;
    }
}

void BallRemoval::simulationUpdate(float delta)
{
    auto ball = _targetBall.lock();
    if (!ball)
    {
        return;
    }
    if (ball->scene() != scene())
    {
        _targetBall.reset();
        return;
    }
    _remaining -= delta;
    if (_remaining <= 0.0f)
    {
        _targetBall.reset();
        ball->despawn([](Node* removed)
        {
            bg2e_log_info << "Removed " << removed->name() << bg2e_log_end;
        });
    }
}

void BallRemoval::simulationStopped() noexcept
{
    _targetBall.reset();
    _remaining = 0.0f;
}

void registerBallZones(bg2e::plugin::ComponentRegistrar& registrar)
{
    bg2e::reflection::TypeInfoBuilder<BallLauncher> launch(BallLauncher::staticTypeName());
    launch.displayName("Ball launcher");
    launch.property("target", &BallLauncher::target, &BallLauncher::setTarget)
        .displayName("Launch target ID");
    launch.property("initialSpeed", &BallLauncher::initialSpeed, &BallLauncher::setInitialSpeed)
        .displayName("Initial speed").min(0.0f);
    registrar.registerEditableComponent<BallLauncher>(launch.build());

    bg2e::reflection::TypeInfoBuilder<BallRemoval> remove(BallRemoval::staticTypeName());
    remove.displayName("Ball Removal");
    remove.property("launcher", &BallRemoval::launcher, &BallRemoval::setLauncher)
        .displayName("Launcher node ID");
    remove.property("despawnDelay", &BallRemoval::despawnDelay, &BallRemoval::setDespawnDelay)
        .displayName("Despawn Delay");
    registrar.registerEditableComponent<BallRemoval>(remove.build());
}

}

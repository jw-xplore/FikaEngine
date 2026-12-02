#include "character.h"

using namespace FikaEngine;

void Character::init(Entity& owner)
{
    // Setup components
    rbCmp = static_cast<RigidBodyComponent*>(FikaServers::getECSManager().findComponent(owner, RigidBodyComponent::componentId));
    body = rbCmp->getBody();

    meleeCmp = static_cast<MeleeComponent*>(FikaServers::getECSManager().findComponent(owner, MeleeComponent::componentId));
    spritesheetCmp = static_cast<SpritesheetComponent*>(FikaServers::getECSManager().findComponent(owner, SpritesheetComponent::componentId));
    meshCmp = static_cast<MeshComponent*>(FikaServers::getECSManager().findComponent(owner, MeshComponent::componentId));

    healthCmp = static_cast<HealthComponent*>(FikaServers::getECSManager().findComponent(owner, HealthComponent::componentId));
    healthCmp->onDeath.addListener([this](Entity& entity) { onDeath(entity); });
}

void Character::onDeath(Entity& entity)
{
    FikaServers::getECSManager().removeEntity(entity);
}

void Character::move(float dt, glm::vec3 velocity)
{
    // Dashing
    if (dashTimer > 0.0f)
    {
        dashTimer -= dt;
        body->velocity = dashDirection * dashSpeed;
        return;
    }

    // Movement
    body->velocity = velocity;

    // Direction
    float right = velocity.x;

    if (right > 0.0f)
    {
        meleeCmp->setDirection(glm::vec3(1, 0, 0));
        meshCmp->getMeshInstance()->setCustomScale(glm::vec3(1, 1, 1));
    }
    else if (right < 0.0f)
    {
        meleeCmp->setDirection(glm::vec3(-1, 0, 0));
        meshCmp->getMeshInstance()->setCustomScale(glm::vec3(-1, 1, 1));
    }
}

void Character::attack()
{
    // Start next attack
    int attackId = meleeCmp->getNextAttack();
    meleeCmp->startAttack(attackId);
    spritesheetCmp->setAnimationTime(0.0f);
}

void Character::applyDamage(int damage)
{
    healthCmp->dealDamage(damage);
}

void Character::dash(glm::vec3 direction)
{
    dashDirection = direction;
    dashTimer = maxDashTime;
}
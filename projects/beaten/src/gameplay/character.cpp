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
    //healthCmp->onDeath.addListener([this](Entity& entity) { onDeath(entity); });
}

void Character::onDeath(Entity& entity)
{
    //FikaServers::getECSManager().removeEntity(entity);
}

void Character::move(float dt, glm::vec3 direction)
{
    // Stunned
    if (stunTimer > 0.0f)
    {
        stunTimer -= dt;
        dashTimer = 0.0f;
        meleeCmp->cancelCurrentAttack();

        slowdown(dt);
        return;
    }

    // Dashing
    if (dashTimer > 0.0f)
    {
        dashTimer -= dt;
        body->velocity = dashDirection * dashSpeed;
        return;
    }

    // Slowdown
    if (direction == glm::vec3(0.0f))
    {
        slowdown(dt);
        return;
    }

    direction = glm::normalize(direction);

    // Movement
    float accValue = acceleration;
    if (glm::dot(body->velocity, direction) < 0)
    {
        accValue = decceleration;
    }

    body->velocity += direction * accValue * dt;

    if (glm::length(body->velocity) > speed)
    {
        body->velocity = direction * speed;
    }

    // Direction
    float right = direction.x;
    lastDirection = direction;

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

void Character::attack(bool heavy)
{
    // Stunned
    if (stunTimer > 0.0f)
    {
        meleeCmp->cancelCurrentAttack();
        return;
    }

    // Start next attack
    int attackId = meleeCmp->getNextAttack();

    if (heavy)
    {
        meleeCmp->startHeavyAttack();
    }
    else
    {
        meleeCmp->startAttack(attackId);
    }

    spritesheetCmp->setAnimationTime(0.0f);
}

void Character::applyDamage(int damage)
{
    healthCmp->dealDamage(damage);
}

void Character::dash(glm::vec3 direction)
{
    // Stunned
    if (stunTimer > 0.0f)
    {
        return;
    }

    dashDirection = direction;
    dashTimer = maxDashTime;
}

void Character::tossAway(glm::vec3 force, float stunTime)
{
    stunTimer = stunTime;
    PhysicsSolver::applyForce(*body, force);
}

void Character::slowdown(float dt)
{
    if (body->velocity == glm::vec3(0.0f))
    {
        return;
    }

    glm::vec3 prevDir = glm::normalize(body->velocity);
    body->velocity -= prevDir * decceleration * dt;
    if (glm::dot(body->velocity, prevDir) < 1)
    {
        body->velocity = glm::vec3(0.0f);
    }
}
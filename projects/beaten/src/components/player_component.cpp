#include "player_component.h"
#include "core/fika_servers.h"
#include "core/ecs/ecs_manager.h"
#include "core/ecs/entity.h"
#include <string>
#include "arena_component.h"
#include "../gameplay/gamemode_story.h"

const unsigned int PlayerComponent::componentId;

//-------------------------------------------------------
// Component
//-------------------------------------------------------

void PlayerComponent::start()
{
    Camera* camera = FikaServers::getCameraManager().getMainCamera();
    cameraOffset = glm::vec3(0, 5, 25);
    camera->setFov(10);
    camera->setRotation(270, -10);

    // Setup components
    rbCmp = static_cast<RigidBodyComponent*>(FikaServers::getECSManager().findComponent(*owner, RigidBodyComponent::componentId));
    body = rbCmp->getBody();

    meleeCmp = static_cast<MeleeComponent*>(FikaServers::getECSManager().findComponent(*owner, MeleeComponent::componentId));
    spritesheetCmp = static_cast<SpritesheetComponent*>(FikaServers::getECSManager().findComponent(*owner, SpritesheetComponent::componentId));
    meshCmp = static_cast<MeshComponent*>(FikaServers::getECSManager().findComponent(*owner, MeshComponent::componentId));
    healthCmp = static_cast<HealthComponent*>(FikaServers::getECSManager().findComponent(*owner, HealthComponent::componentId));

    // Melee setup
    meleeCmp->getAttacks().push_back(MeleeAttack(10, 2.0f, 0.1f, 0.0f, 0.25f));
    meleeCmp->getAttacks().push_back(MeleeAttack(10, 2.0f, 0.1f, 0.0f, 0.25f));
    meleeCmp->getAttacks().push_back(MeleeAttack(10, 2.0f, 0.1f, 0.0f, 0.25f));
    meleeCmp->getAttacks().push_back(MeleeAttack(15, 2.0f, 0.2f, 20.0f, 0.5f));
    meleeCmp->setHeavyAttack(MeleeAttack(20, 3.0f, 0.3f, 20.0f, 0.5f));

    // Animation setup
    float attackTime0 = meleeCmp->getAttacks()[0].getAttackTime() * 1.5f;
    float attackTime1 = meleeCmp->getAttacks()[3].getAttackTime() * 1.0f;

    /*
    spritesheetCmp->addAnimation("die", 3, 0.8f);
    spritesheetCmp->addAnimation("damaged", 1, 1.0f);
    spritesheetCmp->addAnimation("attack3", 3, attackTime1);
    spritesheetCmp->addAnimation("attack2", 2, attackTime0);
    spritesheetCmp->addAnimation("attack1", 2, attackTime0);
    */
    spritesheetCmp->addAnimation("attack0", 3, attackTime0);
    spritesheetCmp->addAnimation("run", 7, 0.75f);
    spritesheetCmp->addAnimation("idle", 2, 1.5f);

    spritesheetCmp->setAnimationPlaying(true);

    character.init(*owner);
    FikaServers::getGameManager().setPlayerEntity(*owner);

    // Setup hud
    hud.init();
    hud.hpProgress->setMaxValue(healthCmp->getMaxHp());
    hud.hpProgress->setValue(healthCmp->getHp());

    // Game mode
    gameMode = static_cast<GameModeStory*>(FikaServers::getLevelManager().getCurrentLevel()->gameMode);
}

void PlayerComponent::update(float dt)
{
    if (!healthCmp->isAlive())
    {
        spritesheetCmp->selectAnimation("die");
        spritesheetCmp->setAnimationLooping(false);
        character.slowdown(dt);
        meleeCmp->cancelCurrentAttack();

        updateCamera(dt);
        return;
    }

    attack(dt);
    movement(dt);
    animationHandling(dt);
    hudUpdate(dt);

    // Cam move
    updateCamera(dt);
}

void PlayerComponent::onRemove()
{
    hud.canvas->clear();
}

nlohmann::json PlayerComponent::serialize()
{
    nlohmann::json js = nlohmann::json::object();
    js["id"] = componentId;

    return js;
}

void PlayerComponent::deserialize(nlohmann::json js)
{

}

void PlayerComponent::movement(float dt)
{
    InputManager& inputMngr = FikaServers::getInputManager();
    const float inputTreshold = 0.05f;

    // Keyboard
    float fp = inputMngr.isKeyHeld(Key::W) * -1;
    float fn = inputMngr.isKeyHeld(Key::S);
    float forward = fp + fn;

    float rp = inputMngr.isKeyHeld(Key::D);
    float rn = inputMngr.isKeyHeld(Key::A) * -1;
    float right = rp + rn;

    // Gamepad
    if (forward == 0)
    {
        forward = inputMngr.getGamepadAxis(Gamepad::LS_Y);
    }

    if (right == 0)
    {
        right = inputMngr.getGamepadAxis(Gamepad::LS_X);
    }

    // Apply movement
    lastDirection = glm::vec3(right, 0, forward);
    bool isMoving = false;

    if (right != 0 || forward != 0)
    {
        lastDirection = glm::normalize(lastDirection);
        isMoving = true;
    }
    
    // Cancel attack
    if (isMoving && meleeCmp->isAttacking())
    {
        meleeCmp->cancelCurrentAttack();
    }

    glm::vec3 velocity = glm::vec3(right, 0, forward) * speed;
    character.move(dt, velocity);

    // Dashing
    if (inputMngr.isKeyPressed(Key::Shift) || inputMngr.isGamepadButtonPressed(Gamepad::RightBumper))
    {
        if (character.isDashing())
            return;

        character.dash(lastDirection);
    }
}

void PlayerComponent::updateCamera(float dt)
{
    glm::vec3 pos = body->transform.getLocalPosition();

    FikaServers::getCameraManager().getMainCamera()->setPosition(pos + cameraOffset);
    FikaServers::getAudioManager().setListenerPosition(pos);
}

void PlayerComponent::attack(float dt)
{
    InputManager& inputMngr = FikaServers::getInputManager();

    // Keyboard
    bool attackInput = inputMngr.isKeyPressed(Key::Space);
    bool heavyAttackInput = inputMngr.isKeyPressed(Key::F);

    // Gamepad
    if (!attackInput)
    {
        attackInput = inputMngr.isGamepadButtonPressed(Gamepad::A);
    }

    if (!heavyAttackInput)
    {
        heavyAttackInput = inputMngr.isGamepadButtonPressed(Gamepad::Y);
    }

    if (!attackInput && !heavyAttackInput)
    {
        return;
    }

    // Start attack
    EMeleeAttackState state = meleeCmp->getAttackState();
    if (state == EMeleeAttackState::None || state == EMeleeAttackState::Hanging)
    {
        character.attack(heavyAttackInput);
    }
}

void PlayerComponent::animationHandling(float dt)
{
    // Stunned
    if (character.isStunned())
    {
        spritesheetCmp->selectAnimation("damaged");
        spritesheetCmp->setAnimationLooping(false);
        return;
    }

    // Attack
    int currentAttack = meleeCmp->getCurrentAttack();

    if (currentAttack >= 0)
    {
        spritesheetCmp->setAnimationLooping(false);

        // Heavy attck
        if (meleeCmp->isUsingHeavyAttack())
        {
            spritesheetCmp->selectAnimation("attack3");
            return;
        }

        std::string anim = "attack" + std::to_string(currentAttack);
        spritesheetCmp->selectAnimation(anim);
        return;
    }

    // Movement
    if (body->velocity != glm::vec3(0.0f))
    {
        spritesheetCmp->selectAnimation("run");
        spritesheetCmp->setAnimationLooping(true);
    }
    else
    {
        spritesheetCmp->selectAnimation("idle");
        spritesheetCmp->setAnimationLooping(true);
    }
}

void PlayerComponent::hudUpdate(float dt)
{
    hud.hpProgress->setValue(healthCmp->getHp());
}

//-------------------------------------------------------
// System
//-------------------------------------------------------

PlayerComponentUpdater::PlayerComponentUpdater()
{
}

void PlayerComponentUpdater::init(size_t poolSize)
{
	PlayerComponentUpdater* updater = new PlayerComponentUpdater();
    updater->components.init("Player Components", poolSize);
	updater->targetComponentId = PlayerComponent::componentId;

	FikaServers::getECSManager().registerUpdaters(updater);
}

void PlayerComponentUpdater::update(float dt)
{
	int size = components.getUsedAmount();

	for (size_t i = 0; i < size; i++)
	{
		components[i].update(dt);
	}
}

ECSComponent* PlayerComponentUpdater::addComponent()
{
	return components.allocate();
}

void PlayerComponentUpdater::removeComponent(ECSComponent& component)
{
    PlayerComponent* casted = static_cast<PlayerComponent*>(&component);
    assert(casted != nullptr);
    components.remove(casted);
}

void PlayerComponentUpdater::clear()
{
    entityOwnedComponents.clear();
    components.deallocate();
}

ECSComponent* PlayerComponentUpdater::getComponentById(int id)
{
	return &components[id];
}
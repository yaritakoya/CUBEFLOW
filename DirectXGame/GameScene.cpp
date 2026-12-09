#include "GameScene.h"
#include "MyMath.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace {
constexpr uint32_t kBlocksPerLine = 10;
constexpr float kBlockSpacing = 2.0f;
constexpr float kLowGravityDuration = 1.5f;
constexpr float kLowGravityCooldownDuration = 4.0f;
constexpr float kInvincibilityBlinkDuration = 0.5f;

std::array<int, 4> GenerateProjectileIndices() {
	std::array<int, 4> indices{};
	for (size_t i = 0; i < indices.size(); ++i) {
		int index = 0;
		bool isDuplicate = false;
		do {
			index = 1 + rand() % (kBlocksPerLine - 2);
			isDuplicate = std::find(indices.begin(), indices.begin() + i, index) != indices.begin() + i;
		} while (isDuplicate);
		indices[i] = index;
	}
	return indices;
}

void DeleteBlocks(std::vector<WorldTransform*>& blocks) {
	for (WorldTransform* block : blocks) {
		delete block;
	}
	blocks.clear();
}

void CreateBlockLine(std::vector<WorldTransform*>& blocks, bool isHorizontal, float fixedCoordinate) {
	for (uint32_t i = 0; i < kBlocksPerLine; ++i) {
		WorldTransform* block = new WorldTransform();
		block->Initialize();
		block->translation_.x = isHorizontal ? kBlockSpacing * i : fixedCoordinate;
		block->translation_.y = isHorizontal ? fixedCoordinate : kBlockSpacing * i;
		block->translation_.z = 0.0f;
		block->matWorld_ = MakeAffineMatrix(block->scale_, block->rotation_, block->translation_);
		block->TransferMatrix();
		blocks.push_back(block);
	}
}

template <typename DrawBlock>
void DrawBlocks(const std::vector<WorldTransform*>& blocks, DrawBlock drawBlock) {
	for (WorldTransform* block : blocks) {
		if (block) {
			drawBlock(block);
		}
	}
}

int GetPlayerSide(const Vector3& position) {
	const float sideDistances[] = {
		position.y + 1.0f,
		19.0f - position.y,
		19.0f - position.x,
		position.x + 1.0f,
	};
	int closestSide = 0;
	for (int side = 1; side < 4; ++side) {
		if (sideDistances[side] < sideDistances[closestSide]) {
			closestSide = side;
		}
	}
	return closestSide;
}
} // namespace

// デストラクタ
GameScene::~GameScene() {
	Release();
}

void GameScene::Release() {
	delete skySphere_;
	skySphere_ = nullptr;
	delete modelBlock_;
	modelBlock_ = nullptr;
	delete modelPrediction_;
	modelPrediction_ = nullptr;
	delete modelDust_;
	modelDust_ = nullptr;
	itemBlockTransform_.Initialize();
	isItemBlockActive_ = false;
	delete debugCamera_;
	debugCamera_ = nullptr;
	for (Sprite* sprite : startCountdownSprites_) {
		delete sprite;
	}
	startCountdownSprites_.fill(nullptr);
	delete startCountdownGlowSprite_;
	startCountdownGlowSprite_ = nullptr;
	delete gameOverSprite_;
	gameOverSprite_ = nullptr;
	delete gameOverRetrySprite_;
	gameOverRetrySprite_ = nullptr;
	delete gameOverTitleOptionSprite_;
	gameOverTitleOptionSprite_ = nullptr;
	delete gameClearSprite_;
	gameClearSprite_ = nullptr;
	for (ConfettiPiece& piece : clearConfetti_) {
		delete piece.sprite;
		piece.sprite = nullptr;
	}
	for (ConfettiPiece& piece : clearRainConfetti_) {
		delete piece.sprite;
		piece.sprite = nullptr;
	}
	delete gameOverDimSprite_;
	gameOverDimSprite_ = nullptr;
	for (Sprite* sprite : timerFrameSprites_) delete sprite;
	timerFrameSprites_.fill(nullptr);
	for (Sprite* sprite : menuHintSprites_) delete sprite;
	menuHintSprites_.fill(nullptr);
	for (Sprite* sprite : pauseMenuSprites_) delete sprite;
	pauseMenuSprites_.fill(nullptr);
	for (Sprite* sprite : uiTextSprites_) delete sprite;
	uiTextSprites_.fill(nullptr);
	delete gameControlsSprite_;
	gameControlsSprite_ = nullptr;
	for (Sprite* sprite : timerDigitSprites_) {
		delete sprite;
	}
	timerDigitSprites_.fill(nullptr);
	delete timerBarBackgroundSprite_;
	timerBarBackgroundSprite_ = nullptr;
	delete timerBarSprite_;
	timerBarSprite_ = nullptr;

	for (std::vector<WorldTransform*>& worldTransformBlockLine : worldTransformBlocks_) {
		for (WorldTransform* worldTransformBlock : worldTransformBlockLine) {
			delete worldTransformBlock;
		}
	}
	worldTransformBlocks_.clear();

	DeleteBlocks(blockLine1_);
	DeleteBlocks(blockLine2_);
	DeleteBlocks(blockLine3_);
}

void GameScene::StartPlayerDeath() {
	if (deathTimer_ >= 0.0f) return;
	deathTimer_ = 0.0f;
	playerStageVelocity_ = {};
	for (size_t i = 0; i < burstParticles_.size(); ++i) {
		BurstParticle& particle = burstParticles_[i];
		const float angle = 6.2831853f * static_cast<float>(i) / static_cast<float>(burstParticles_.size());
		const float speed = 0.16f + 0.025f * static_cast<float>(i % 5);
		particle.transform.Initialize();
		particle.transform.translation_ = worldTransform_.translation_;
		particle.transform.scale_ = {0.42f, 0.42f, 0.42f};
		particle.velocity = {cosf(angle) * speed, sinf(angle) * speed, 0.0f};
		particle.life = 0.75f + 0.25f * static_cast<float>(i % 4) / 3.0f;
	}
}

void GameScene::StartClearConfetti() {
	for (size_t i = 0; i < clearConfetti_.size(); ++i) {
		ConfettiPiece& piece = clearConfetti_[i];
		const bool launchFromLeft = i % 2 == 0;
		const float spread = static_cast<float>(rand() % 100) / 100.0f;
		piece.x = launchFromLeft ? 86.0f : 1194.0f;
		piece.y = 650.0f + static_cast<float>(rand() % 45);
		piece.velocityX = (launchFromLeft ? 1.0f : -1.0f) * (3.0f + spread * 5.0f);
		piece.velocityY = -(7.0f + static_cast<float>(rand() % 100) / 11.0f);
		piece.rotation = static_cast<float>(rand() % 628) / 100.0f;
		piece.rotationSpeed = (static_cast<float>(rand() % 100) / 100.0f - 0.5f) * 0.24f;
		piece.life = 2.8f + static_cast<float>(rand() % 100) / 100.0f;
	}
	for (ConfettiPiece& piece : clearRainConfetti_) {
		piece.life = -1.0f;
	}
}

void GameScene::SpawnDustPuff(const Vector3& position, size_t particleCount, float strength) {
	size_t spawned = 0;
	for (DustParticle& particle : dustParticles_) {
		if (particle.life > 0.0f) continue;
		const float angle = static_cast<float>(rand() % 628) / 100.0f;
		const float speed = (0.012f + static_cast<float>(rand() % 10) * 0.001f) * strength;
		particle.transform.Initialize();
		particle.transform.translation_ = {
			position.x + cosf(angle) * 0.22f * strength,
			position.y - 0.48f + sinf(angle) * 0.08f * strength,
			position.z - 0.2f,
		};
		particle.velocity = {cosf(angle) * speed, (0.018f + static_cast<float>(rand() % 10) * 0.002f) * strength, 0.0f};
		particle.maxLife = 0.38f + static_cast<float>(rand() % 20) * 0.01f;
		particle.life = particle.maxLife;
		const float size = (0.06f + static_cast<float>(rand() % 6) * 0.01f) * strength;
		particle.transform.scale_ = {size, size, size};
		particle.transform.matWorld_ = MakeAffineMatrix(particle.transform.scale_, particle.transform.rotation_, particle.transform.translation_);
		particle.transform.TransferMatrix();
		if (++spawned >= particleCount) break;
	}
}

// ブロックBの生成
void GameScene::InitializeBlockLine1() {
	CreateBlockLine(blockLine1_, true, 20.0f);
}

// ブロックCの生成
void GameScene::InitializeBlockLine2() {
	CreateBlockLine(blockLine2_, false, 20.0f);
}

// ブロックDの生成
void GameScene::InitializeBlockLine3() {
	CreateBlockLine(blockLine3_, false, -2.0f);
}

// 初期化
void GameScene::Initialize() {
	// 再入場時は前回シーンのリソースを解放して、初期状態から作り直す。
	Release();
	animationTimer_ = 0.0f;
	skyTexture_ = 0;
	blockAnimation_ = BlockAnimation::Wave;
	gimmickSchedulePhase_ = 0;
	gimmickScheduleStep_ = 0;
	stageRotation_ = 0.0f;
	targetStageRotation_ = 0.0f;
	playerGravityStageRotation_ = 0.0f;
	isStageRotating_ = false;
	itemSpawnTimer_ = 2.0f;
	invincibilityTimer_ = 0.0f;
	lowGravityTimer_ = 0.0f;
	lowGravityCooldownTimer_ = 0.0f;
	isItemBlockActive_ = false;
	isPlayerGrounded_ = false;
	isDebugCameraActive_ = false;
	modelBlock_ = Model::Create();
	modelPrediction_ = Model::Create();
	hazardBlockColor_.Initialize();
	hazardBlockColor_.SetColor({1.0f, 0.0f, 0.0f, 1.0f});
	itemBlockColor_.Initialize();
	itemBlockColor_.SetColor({1.0f, 0.78f, 0.12f, 1.0f});
	playerInvincibleColor_.Initialize();
	playerInvincibleColor_.SetColor({1.0f, 0.78f, 0.12f, 1.0f});
	playerLowGravityColor_.Initialize();
	playerLowGravityColor_.SetColor({0.12f, 0.32f, 1.0f, 1.0f});
	playerDamageTimer_ = 0.0f;
	deathTimer_ = -1.0f;
	isGameOver_ = false;
	isGameClear_ = false;
	gameClearTimer_ = 0.0f;
	gameTimer_ = 30.0f;
	gameOverTimer_ = 0.0f;
	isReturnToTitleRequested_ = false;
	isRetryRequested_ = false;
	isPaused_ = false;
	pauseMenuSelection_ = 0;
	for (BurstParticle& particle : burstParticles_) {
		particle.transform.Initialize();
		particle.life = 0.0f;
	}
	for (DustParticle& particle : dustParticles_) {
		particle.transform.Initialize();
		particle.life = 0.0f;
		particle.maxLife = 0.0f;
	}
	dustEmissionTimer_ = 0.0f;
	if (modelPrediction_) {
		modelPrediction_->SetAlpha(0.3f);
	}
	modelDust_ = Model::CreateSphere(8, 8);
	if (modelDust_) {
		modelDust_->SetAlpha(0.72f);
	}
	dustParticleColor_.Initialize();
	for (WorldTransform& predictionTransform : predictionTransforms_) {
		predictionTransform.Initialize();
	}
	predictionCount_ = 0;
	startCountdownTimer_ = 0.0f;
	isStartCountdownActive_ = true;
	isStartCountdownReady_ = false;
	const char* countdownTextures[] = {"countdown3.png", "countdown2.png", "countdown1.png", "countdownStart.png"};
	for (size_t i = 0; i < startCountdownSprites_.size(); ++i) {
		const uint32_t texture = TextureManager::Load(countdownTextures[i]);
		Sprite*& sprite = startCountdownSprites_[i];
		sprite = Sprite::Create(texture, {0.0f, 0.0f});
		if (sprite) {
			sprite->SetSize(i == 3 ? Vector2{800.0f, 245.0f} : Vector2{280.0f, 280.0f});
		}
	}
	startCountdownGlowSprite_ = Sprite::Create(TextureManager::Load("countdownStart.png"), {0.0f, 0.0f});
	if (startCountdownGlowSprite_) {
		startCountdownGlowSprite_->SetSize({860.0f, 265.0f});
	}
	gameOverSprite_ = Sprite::Create(TextureManager::Load("gameOver.png"), {0.0f, 0.0f});
	if (gameOverSprite_) {
		gameOverSprite_->SetSize({581.0f, 187.0f});
		gameOverSprite_->SetColor({1.0f, 1.0f, 1.0f, 0.0f});
	}
	gameOverRetrySprite_ = Sprite::Create(TextureManager::Load("gameOverRetry.png"), {0.0f, 0.0f});
	if (gameOverRetrySprite_) gameOverRetrySprite_->SetSize({240.0f, 50.0f});
	gameOverTitleOptionSprite_ = Sprite::Create(TextureManager::Load("gameOverTitleOption.png"), {0.0f, 0.0f});
	if (gameOverTitleOptionSprite_) gameOverTitleOptionSprite_->SetSize({240.0f, 50.0f});
	gameClearSprite_ = Sprite::Create(TextureManager::Load("gameClear.png"), {349.5f, 266.5f});
	if (gameClearSprite_) {
		gameClearSprite_->SetSize({581.0f, 187.0f});
	}
	const uint32_t confettiTexture = TextureManager::Load("white1x1.png");
	const Vector4 confettiColors[] = {
		{1.0f, 0.22f, 0.25f, 1.0f}, {1.0f, 0.78f, 0.12f, 1.0f},
		{0.2f, 0.85f, 0.48f, 1.0f}, {0.2f, 0.62f, 1.0f, 1.0f},
		{0.78f, 0.38f, 1.0f, 1.0f}, {1.0f, 0.48f, 0.72f, 1.0f},
	};
	for (size_t i = 0; i < clearConfetti_.size(); ++i) {
		ConfettiPiece& piece = clearConfetti_[i];
		piece.x = 0.0f;
		piece.y = 0.0f;
		piece.life = 0.0f;
		piece.color = confettiColors[i % 6];
		piece.sprite = Sprite::Create(confettiTexture, {piece.x, piece.y}, piece.color);
		if (piece.sprite) {
			piece.sprite->SetSize({5.0f + static_cast<float>(rand() % 6), 10.0f + static_cast<float>(rand() % 9)});
		}
	}
	for (size_t i = 0; i < clearRainConfetti_.size(); ++i) {
		ConfettiPiece& piece = clearRainConfetti_[i];
		piece.life = -1.0f;
		piece.color = confettiColors[(i + 2) % 6];
		piece.sprite = Sprite::Create(confettiTexture, {0.0f, 0.0f}, piece.color);
		if (piece.sprite) {
			piece.sprite->SetSize({5.0f + static_cast<float>(rand() % 6), 10.0f + static_cast<float>(rand() % 9)});
		}
	}
	gameOverDimSprite_ = Sprite::Create(TextureManager::Load("black1x1.png"), {0.0f, 0.0f});
	if (gameOverDimSprite_) {
		gameOverDimSprite_->SetSize({1280.0f, 720.0f});
		gameOverDimSprite_->SetColor({0.0f, 0.0f, 0.0f, 0.0f});
	}
	const uint32_t uiPixelTexture = TextureManager::Load("white1x1.png");
	auto createUiRects = [uiPixelTexture](auto& sprites) {
		for (Sprite*& sprite : sprites) {
			sprite = Sprite::Create(uiPixelTexture, {0.0f, 0.0f});
		}
	};
	createUiRects(timerFrameSprites_);
	createUiRects(menuHintSprites_);
	createUiRects(pauseMenuSprites_);
	const char* uiTextTextures[] = {"uiMenuLabel.png", "uiTimeLabel.png", "uiPauseTitle.png", "uiResume.png", "uiRetry.png", "uiTitleOption.png", "uiPauseControls.png"};
	const Vector2 uiTextSizes[] = {{146.0f, 34.0f}, {54.0f, 23.0f}, {172.0f, 42.0f}, {120.0f, 32.0f}, {100.0f, 32.0f}, {100.0f, 32.0f}, {360.0f, 28.0f}};
	for (size_t i = 0; i < uiTextSprites_.size(); ++i) {
		uiTextSprites_[i] = Sprite::Create(TextureManager::Load(uiTextTextures[i]), {0.0f, 0.0f});
		if (uiTextSprites_[i]) uiTextSprites_[i]->SetSize(uiTextSizes[i]);
	}
	gameControlsSprite_ = Sprite::Create(TextureManager::Load("uiGameControls.png"), {0.0f, 0.0f});
	if (gameControlsSprite_) gameControlsSprite_->SetSize({440.0f, 155.0f});
	const uint32_t digitTexture = TextureManager::Load("timerDigits.png");
	for (size_t i = 0; i < timerDigitSprites_.size(); ++i) {
		timerDigitSprites_[i] = Sprite::Create(digitTexture, {590.0f + static_cast<float>(i) * 48.0f, 34.0f});
		if (timerDigitSprites_[i]) {
			timerDigitSprites_[i]->SetSize({44.0f, 52.0f});
		}
	}
	timerBarBackgroundSprite_ = Sprite::Create(uiPixelTexture, {0.0f, 0.0f});
	timerBarSprite_ = Sprite::Create(uiPixelTexture, {0.0f, 0.0f});

	// プレイヤーもブロックと同じ3Dモデルで描画する。
	worldTransform_.Initialize();
	playerStagePosition_ = {8.0f, 9.0f, 0.0f};
	worldTransform_.translation_ = playerStagePosition_;
	worldTransform_.scale_ = {0.55f, 0.55f, 0.55f};
	worldTransform_.matWorld_ = MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
	worldTransform_.TransferMatrix();
	itemBlockTransform_.Initialize();
	itemBlockTransform_.scale_ = worldTransform_.scale_;
	itemBlockStagePosition_ = {13.0f, 9.0f, 0.0f};
	itemBlockTransform_.translation_ = itemBlockStagePosition_;
	itemBlockTransform_.matWorld_ = MakeAffineMatrix(itemBlockTransform_.scale_, itemBlockTransform_.rotation_, itemBlockTransform_.translation_);
	itemBlockTransform_.TransferMatrix();
	followHazardStagePosition_ = {9.0f, 16.0f, 0.0f};
	isFollowHazardActive_ = false;
	followHazardTransform_.Initialize();
	followHazardTransform_.scale_ = {0.62f, 0.62f, 0.62f};
	followHazardTransform_.translation_ = followHazardStagePosition_;
	followHazardTransform_.matWorld_ = MakeAffineMatrix(followHazardTransform_.scale_, followHazardTransform_.rotation_, followHazardTransform_.translation_);
	followHazardTransform_.TransferMatrix();
	playerStageVelocity_ = {};
	playerJumpCount_ = 0;
	isPlayerJumpSpinning_ = false;
	isPlayerSpinAroundY_ = false;
	playerJumpSpinAngle_ = 0.0f;
	playerFacingDirection_ = 1.0f;
	playerJumpSpinDirection_ = 1.0f;

	camera_.Initialize();
	// ステージ外枠（X/Y: -2〜20）の中心を見るように配置する。
	camera_.translation_ = {9.0f, 9.0f, -31.0f};
	camera_.UpdateMatrix();

	// タイトルと同じ、照明の影響を受けない内向き天球を設定する。
	skySphere_ = Model::CreateSphere(64, 128);
	if (skySphere_) {
		for (const auto& mesh : skySphere_->GetMeshes()) {
			if (mesh && mesh->GetMaterial()) {
				Material* material = mesh->GetMaterial();
				material->ambient_ = {1.0f, 1.0f, 1.0f};
				material->diffuse_ = {0.0f, 0.0f, 0.0f};
				material->specular_ = {0.0f, 0.0f, 0.0f};
			}
		}
	}
	skySphereTransform_.Initialize();
	skySphereTransform_.scale_ = {-500.0f, -500.0f, -500.0f};
	skySphereTransform_.translation_ = camera_.translation_;
	skySphereTransform_.matWorld_ = MakeAffineMatrix(skySphereTransform_.scale_, skySphereTransform_.rotation_, skySphereTransform_.translation_);
	skySphereTransform_.TransferMatrix();
	skyTexture_ = TextureManager::Load("caveBrown.png");

	// ブロックAの設定
	const uint32_t kNumBlockVirtcal = 1;
	const uint32_t kNumBlockHorizontal = 10;
	const float kBlockWidth = 2.0f;

	worldTransformBlocks_.resize(kNumBlockVirtcal);

	for (uint32_t i = 0; i < kNumBlockVirtcal; i++) {
		worldTransformBlocks_[i].resize(kNumBlockHorizontal);
	}

	// ブロックA生成
	for (uint32_t i = 0; i < kNumBlockVirtcal; i++) {
		for (uint32_t j = 0; j < kNumBlockHorizontal; j++) {
			worldTransformBlocks_[i][j] = new WorldTransform();
			worldTransformBlocks_[i][j]->Initialize();

			worldTransformBlocks_[i][j]->translation_.x = kBlockWidth * j;
			worldTransformBlocks_[i][j]->translation_.y = -2.0f;
			worldTransformBlocks_[i][j]->translation_.z = 0.0f;

			worldTransformBlocks_[i][j]->matWorld_ = MakeAffineMatrix(worldTransformBlocks_[i][j]->scale_, worldTransformBlocks_[i][j]->rotation_, worldTransformBlocks_[i][j]->translation_);

			worldTransformBlocks_[i][j]->TransferMatrix();
		}
	}

	// 1番用の初期値
	waveLine_ = 0;
	isWaveReverse_ = (rand() % 2) != 0;
	waveTimer_ = 0.0f;

	// 2番用の初期値
	oddEvenLine_ = 0;
	oddEvenTimer_ = 0.0f;

	// 3番用の初期値
	randomIndices_ = GenerateProjectileIndices();
	randomTimer_ = 0.0f;
	// 5番用の初期値
	halfFloorTimer_ = 0.0f;
	isHalfFloorLeft_ = true;

	// ブロックB・C・Dを生成
	InitializeBlockLine1();
	InitializeBlockLine2();
	InitializeBlockLine3();

	// デバッグカメラ
	debugCamera_ = new DebugCamera(1280, 720);
}

void GameScene::BeginStartCountdown() {
	startCountdownTimer_ = 0.0f;
	isStartCountdownReady_ = true;
}

// 更新
void GameScene::Update() {
	if (isRetryRequested_ || isReturnToTitleRequested_) return;
	if (!isStartCountdownReady_) {
		return;
	}

	// 3、2、1、STARTの演出が終わるまで、物理・入力・ブロックアニメーションを停止する。
	if (isStartCountdownActive_) {
		skySphereTransform_.rotation_.y += 0.02f * 0.025f;
		skySphereTransform_.translation_ = camera_.translation_;
		skySphereTransform_.matWorld_ = MakeAffineMatrix(skySphereTransform_.scale_, skySphereTransform_.rotation_, skySphereTransform_.translation_);
		skySphereTransform_.TransferMatrix();
		startCountdownTimer_ += 1.0f / 60.0f;
		camera_.translation_ = {worldTransform_.translation_.x, worldTransform_.translation_.y, -14.0f};
		camera_.UpdateMatrix();
		if (startCountdownTimer_ >= 3.7f) {
			isStartCountdownActive_ = false;
		}
		return;
	}
	Input* input = Input::GetInstance();
	if (isPaused_) {
		if (input->TriggerKey(DIK_ESCAPE)) {
			isPaused_ = false;
			return;
		}
		if (input->TriggerKey(DIK_UP) || input->TriggerKey(DIK_W)) {
			pauseMenuSelection_ = (pauseMenuSelection_ + 2) % 3;
		}
		if (input->TriggerKey(DIK_DOWN) || input->TriggerKey(DIK_S)) {
			pauseMenuSelection_ = (pauseMenuSelection_ + 1) % 3;
		}
		bool activateSelection = input->TriggerKey(DIK_RETURN) || input->TriggerKey(DIK_SPACE);
		if (input->IsTriggerMouse(0)) {
			const Vector2& mouse = input->GetMousePosition();
			if (mouse.x >= 490.0f && mouse.x <= 790.0f) {
				for (int item = 0; item < 3; ++item) {
					const float top = 350.0f + item * 60.0f;
					if (mouse.y >= top && mouse.y <= top + 48.0f) {
						pauseMenuSelection_ = item;
						activateSelection = true;
						break;
					}
				}
			}
		}
		if (activateSelection) {
			if (pauseMenuSelection_ == 0) {
				isPaused_ = false;
			} else if (pauseMenuSelection_ == 1) {
				isRetryRequested_ = true;
			} else {
				isReturnToTitleRequested_ = true;
			}
		}
		return;
	}
	if (!isGameOver_ && !isGameClear_ && input->TriggerKey(DIK_ESCAPE)) {
		isPaused_ = true;
		pauseMenuSelection_ = 0;
		return;
	}
	if (input->IsTriggerMouse(0)) {
		const Vector2& mouse = input->GetMousePosition();
		if (mouse.x >= 36.0f && mouse.x <= 194.0f && mouse.y >= 28.0f && mouse.y <= 74.0f && !isGameOver_ && !isGameClear_) {
			isPaused_ = true;
			pauseMenuSelection_ = 0;
			return;
		}
	}
	// タイトルと同じ速度で天球を回し、常にカメラを中心に置く。
	skySphereTransform_.rotation_.y += 0.02f * 0.025f;
	skySphereTransform_.translation_ = camera_.translation_;
	skySphereTransform_.matWorld_ = MakeAffineMatrix(skySphereTransform_.scale_, skySphereTransform_.rotation_, skySphereTransform_.translation_);
	skySphereTransform_.TransferMatrix();
	// 砂埃は短時間で広がりながら薄くなる。
	for (DustParticle& particle : dustParticles_) {
		if (particle.life <= 0.0f) continue;
		particle.life -= 1.0f / 60.0f;
		particle.transform.translation_.x += particle.velocity.x;
		particle.transform.translation_.y += particle.velocity.y;
		particle.velocity.y -= 0.0008f;
		const float age = 1.0f - particle.life / particle.maxLife;
		const float scale = 0.07f + age * 0.10f;
		particle.transform.scale_ = {scale, scale, scale};
		particle.transform.matWorld_ = MakeAffineMatrix(particle.transform.scale_, particle.transform.rotation_, particle.transform.translation_);
		particle.transform.TransferMatrix();
	}
	const Vector3 cameraTarget = {9.0f, 9.0f, -31.0f};
	constexpr float cameraReturnSpeed = 0.035f;
	camera_.translation_.x += (cameraTarget.x - camera_.translation_.x) * cameraReturnSpeed;
	camera_.translation_.y += (cameraTarget.y - camera_.translation_.y) * cameraReturnSpeed;
	camera_.translation_.z += (cameraTarget.z - camera_.translation_.z) * cameraReturnSpeed;
	camera_.UpdateMatrix();
	if (!isGameOver_ && !isGameClear_ && Input::GetInstance()->TriggerKey(DIK_BACK)) {
		isGameClear_ = true;
		gameClearTimer_ = 0.0f;
		StartClearConfetti();
		return;
	}
	if (!isGameOver_ && !isGameClear_) {
		gameTimer_ = (std::max)(0.0f, gameTimer_ - 1.0f / 60.0f);
		if (gameTimer_ <= 0.0f) {
			isGameClear_ = true;
			gameClearTimer_ = 0.0f;
			StartClearConfetti();
		}
	}
	if (!isGameOver_ && !isGameClear_) {
		const float elapsedGameTime = 30.0f - gameTimer_;
		const int activePhase = elapsedGameTime < 10.0f ? 0 : (elapsedGameTime < 20.0f ? 1 : 2);
		if (activePhase != gimmickSchedulePhase_) {
			// 10秒ごとの区間開始時は、指定列の先頭（1番）から始める。
			gimmickSchedulePhase_ = activePhase;
			gimmickScheduleStep_ = 0;
			blockAnimation_ = BlockAnimation::Wave;
			waveTimer_ = 0.0f;
			waveLine_ = GetPlayerSide(playerStagePosition_);
			isWaveReverse_ = (rand() % 2) != 0;
			oddEvenTimer_ = 0.0f;
			oddEvenLine_ = GetPlayerSide(playerStagePosition_);
			randomTimer_ = 0.0f;
			randomIndices_ = GenerateProjectileIndices();
			halfFloorTimer_ = 0.0f;
			if (activePhase == 2) {
				// 6番は残り10秒で初めて出現し、プレイヤーから最も遠い角を追跡開始位置にする。
				static constexpr std::array<Vector3, 4> spawnCorners = {{
					{1.0f, 1.0f, 0.0f}, {1.0f, 17.0f, 0.0f},
					{17.0f, 1.0f, 0.0f}, {17.0f, 17.0f, 0.0f},
				}};
				float farthestDistanceSquared = -1.0f;
				for (const Vector3& corner : spawnCorners) {
					const float deltaX = corner.x - playerStagePosition_.x;
					const float deltaY = corner.y - playerStagePosition_.y;
					const float distanceSquared = deltaX * deltaX + deltaY * deltaY;
					if (distanceSquared > farthestDistanceSquared) {
						farthestDistanceSquared = distanceSquared;
						followHazardStagePosition_ = corner;
					}
				}
				isFollowHazardActive_ = true;
			}
		}
	}
	if (isGameClear_) {
		gameClearTimer_ += 1.0f / 60.0f;
		for (ConfettiPiece& piece : clearConfetti_) {
			if (piece.life <= 0.0f) continue;
			piece.life -= 1.0f / 60.0f;
			piece.x += piece.velocityX;
			piece.y += piece.velocityY;
			piece.velocityY += 0.18f;
			piece.rotation += piece.rotationSpeed;
		}
		if (gameClearTimer_ >= 0.8f) {
			for (ConfettiPiece& piece : clearRainConfetti_) {
				if (piece.life < 0.0f) {
					piece.x = static_cast<float>(rand() % 1280);
					piece.y = -static_cast<float>(rand() % 720) - 16.0f;
					piece.velocityX = (static_cast<float>(rand() % 100) / 100.0f - 0.5f) * 0.7f;
					piece.velocityY = 2.0f + static_cast<float>(rand() % 100) / 35.0f;
					piece.rotation = static_cast<float>(rand() % 628) / 100.0f;
					piece.rotationSpeed = (static_cast<float>(rand() % 100) / 100.0f - 0.5f) * 0.08f;
					piece.life = 1.0f;
				}
				piece.x += piece.velocityX;
				piece.y += piece.velocityY;
				piece.rotation += piece.rotationSpeed;
				if (piece.y > 735.0f) {
					piece.y = -static_cast<float>(rand() % 180) - 12.0f;
					piece.x = static_cast<float>(rand() % 1280);
				}
			}
		}
		if (gameClearTimer_ >= 3.0f) {
			const float quarterTurn = 3.141592f * 0.5f;
			const float gravityRotation = roundf(stageRotation_ / quarterTurn) * quarterTurn;
			playerStageVelocity_.x -= sinf(gravityRotation) * 0.025f;
			playerStageVelocity_.y -= cosf(gravityRotation) * 0.025f;
			playerStagePosition_.x += playerStageVelocity_.x;
			playerStagePosition_.y += playerStageVelocity_.y;
			const float playerHalfSize = worldTransform_.scale_.x;
			if (playerStagePosition_.x < -1.0f + playerHalfSize) {
				playerStagePosition_.x = -1.0f + playerHalfSize;
				playerStageVelocity_.x = 0.0f;
			} else if (playerStagePosition_.x > 19.0f - playerHalfSize) {
				playerStagePosition_.x = 19.0f - playerHalfSize;
				playerStageVelocity_.x = 0.0f;
			}
			if (playerStagePosition_.y < -1.0f + playerHalfSize) {
				playerStagePosition_.y = -1.0f + playerHalfSize;
				playerStageVelocity_.y = 0.0f;
			} else if (playerStagePosition_.y > 19.0f - playerHalfSize) {
				playerStagePosition_.y = 19.0f - playerHalfSize;
				playerStageVelocity_.y = 0.0f;
			}
			const float offsetX = playerStagePosition_.x - 9.0f;
			const float offsetY = playerStagePosition_.y - 9.0f;
			worldTransform_.translation_ = {
				9.0f + offsetX * cosf(stageRotation_) - offsetY * sinf(stageRotation_),
				9.0f + offsetX * sinf(stageRotation_) + offsetY * cosf(stageRotation_),
				playerStagePosition_.z,
			};
			worldTransform_.matWorld_ = MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
			worldTransform_.TransferMatrix();
		}
		for (int key = 0; key < 256; ++key) {
			if (input->TriggerKey(static_cast<BYTE>(key))) {
				isReturnToTitleRequested_ = true;
			break;
			}
		}
		return;
	}
	if (deathTimer_ >= 0.0f) {
		deathTimer_ += 1.0f / 60.0f;
		for (BurstParticle& particle : burstParticles_) {
			if (particle.life <= 0.0f) continue;
			particle.life -= 1.0f / 60.0f;
			particle.transform.translation_.x += particle.velocity.x;
			particle.transform.translation_.y += particle.velocity.y;
			particle.velocity.y -= 0.006f;
			const float scale = (std::max)(0.02f, particle.life * 0.42f);
			particle.transform.scale_ = {scale, scale, scale};
			particle.transform.rotation_.z += 0.12f;
			particle.transform.matWorld_ = MakeAffineMatrix(particle.transform.scale_, particle.transform.rotation_, particle.transform.translation_);
			particle.transform.TransferMatrix();
		}
		if (deathTimer_ >= 1.0f) {
			isGameOver_ = true;
			gameOverTimer_ += 1.0f / 60.0f;
			// フェードが終わり、操作案内が読めるようになったらR/Tを受け付ける。
			if (gameOverTimer_ >= 1.85f) {
				if (input->TriggerKey(DIK_R)) {
					isRetryRequested_ = true;
				} else if (input->TriggerKey(DIK_T)) {
					isReturnToTitleRequested_ = true;
				}
			}
		}
		if (!isGameOver_ || gameOverTimer_ < 1.85f) {
			return;
		}
	}
	constexpr float deltaTime = 1.0f / 60.0f;
	playerDamageTimer_ = playerDamageTimer_ > deltaTime ? playerDamageTimer_ - deltaTime : 0.0f;
	invincibilityTimer_ = invincibilityTimer_ > deltaTime ? invincibilityTimer_ - deltaTime : 0.0f;
	if (lowGravityTimer_ > 0.0f) {
		lowGravityTimer_ = lowGravityTimer_ > deltaTime ? lowGravityTimer_ - deltaTime : 0.0f;
		if (lowGravityTimer_ <= 0.0f) {
			lowGravityCooldownTimer_ = kLowGravityCooldownDuration;
		}
	} else {
		lowGravityCooldownTimer_ = lowGravityCooldownTimer_ > deltaTime ? lowGravityCooldownTimer_ - deltaTime : 0.0f;
	}

	// アニメーションタイマーは1フレームごとに0.03進むため、60fps換算の0.8秒分を待つ。
	constexpr float wavePreviewDelay = 1.44f;
	constexpr float projectileTravelTime = 2.0f;
	animationTimer_ += 0.03f;
	// Eキーで時計回り、Qキーで逆回転する。
	if (!isGameOver_) {
		if (Input::GetInstance()->TriggerKey(DIK_E)) {
			targetStageRotation_ += 3.141592f * 0.5f;
			isStageRotating_ = true;
		}
		if (Input::GetInstance()->TriggerKey(DIK_Q)) {
			targetStageRotation_ -= 3.141592f * 0.5f;
			isStageRotating_ = true;
		}
	}

	// 目標角度まで一定速度で回転する。
	const float rotationStep = 0.04f;
	const float rotationDifference = targetStageRotation_ - stageRotation_;
	if (fabsf(rotationDifference) <= rotationStep) {
		stageRotation_ = targetStageRotation_;
		isStageRotating_ = false;
	} else {
		stageRotation_ += rotationDifference > 0.0f ? rotationStep : -rotationStep;
	}

	// ステージ回転後の重力方向。ゲームオーバー中は押し戻し判定を止めるが、値は共通で使う。
	constexpr float gravity = 0.025f;
	const float quarterTurn = 3.141592f * 0.5f;
	// 回転中は到着先の向きを基準にして、回転開始フレームから重力を切り替える。
	const float gravityReferenceRotation = isStageRotating_ ? targetStageRotation_ : stageRotation_;
	const float gravityStageRotation = roundf(gravityReferenceRotation / quarterTurn) * quarterTurn;
	const float gravityTurn = gravityStageRotation - playerGravityStageRotation_;
	if (fabsf(gravityTurn) > 0.0001f) {
		// 重力方向の切り替えに合わせて慣性も回し、前の方向へ流れ続けないようにする。
		const float cosine = cosf(gravityTurn);
		const float sine = sinf(gravityTurn);
		const Vector3 previousVelocity = playerStageVelocity_;
		playerStageVelocity_.x = previousVelocity.x * cosine + previousVelocity.y * sine;
		playerStageVelocity_.y = -previousVelocity.x * sine + previousVelocity.y * cosine;
		playerGravityStageRotation_ = gravityStageRotation;
	}
	const float gravityDirectionX = -sinf(gravityStageRotation);
	const float gravityDirectionY = -cosf(gravityStageRotation);
	const float currentFallSpeed = playerStageVelocity_.x * gravityDirectionX + playerStageVelocity_.y * gravityDirectionY;
	if (!isGameOver_ && !isGameClear_ && lowGravityTimer_ <= 0.0f && lowGravityCooldownTimer_ <= 0.0f && input->TriggerKey(DIK_R)) {
		lowGravityTimer_ = kLowGravityDuration;
	}
	const bool isFloatFalling = lowGravityTimer_ > 0.0f && !isPlayerGrounded_ && currentFallSpeed > 0.0f;
	const float gravityScale = isFloatFalling ? 0.12f : 1.0f;
	const float gravityX = gravityDirectionX * gravity * gravityScale;
	const float gravityY = gravityDirectionY * gravity * gravityScale;
	const bool wasPlayerGrounded = isPlayerGrounded_;
	bool didPlayerJumpThisFrame = false;
	float moveDirection = 0.0f;
	if (!isGameOver_) {
	// ワールド下向きの重力をステージ座標へ変換して適用する。
	const float playerHalfSize = worldTransform_.scale_.x;
	if (input->PushKey(DIK_A)) {
		moveDirection -= 1.0f;
	}
	if (input->PushKey(DIK_D)) {
		moveDirection += 1.0f;
	}
	if (moveDirection < 0.0f) {
		playerFacingDirection_ = -1.0f;
	} else if (moveDirection > 0.0f) {
		playerFacingDirection_ = 1.0f;
	}

	// A/Dの画面左右移動をステージ座標へ変換する。
	const float moveSpeed = 0.12f;
	const float playerStageCosine = cosf(stageRotation_);
	const float playerStageSine = sinf(stageRotation_);
	playerStagePosition_.x += playerStageCosine * moveDirection * moveSpeed;
	playerStagePosition_.y -= playerStageSine * moveDirection * moveSpeed;

	// 接地中の通常ジャンプに加え、空中でもう一度だけジャンプできる。
	if (input->TriggerKey(DIK_SPACE) && (isPlayerGrounded_ || playerJumpCount_ < 2)) {
		const float jumpSpeed = 0.45f;
		playerStageVelocity_.x = sinf(gravityStageRotation) * jumpSpeed;
		playerStageVelocity_.y = cosf(gravityStageRotation) * jumpSpeed;
		isPlayerSpinAroundY_ = moveDirection == 0.0f;
		playerJumpSpinDirection_ = isPlayerSpinAroundY_ ? 1.0f : playerFacingDirection_;
		playerJumpSpinAngle_ = 0.0f;
		isPlayerJumpSpinning_ = true;
		isPlayerGrounded_ = false;
		didPlayerJumpThisFrame = true;
		++playerJumpCount_;
	}
	if (isPlayerJumpSpinning_) {
		playerJumpSpinAngle_ += 0.22f * playerJumpSpinDirection_;
		if (fabsf(playerJumpSpinAngle_) >= 6.2831853f) {
			playerJumpSpinAngle_ = 0.0f;
			isPlayerJumpSpinning_ = false;
		}
	}
	if (isFloatFalling) {
		constexpr float maxFloatFallSpeed = 0.10f;
		if (currentFallSpeed > maxFloatFallSpeed) {
			const float excessFallSpeed = currentFallSpeed - maxFloatFallSpeed;
			playerStageVelocity_.x -= gravityDirectionX * excessFallSpeed;
			playerStageVelocity_.y -= gravityDirectionY * excessFallSpeed;
		}
	}
	playerStageVelocity_.x += gravityX;
	playerStageVelocity_.y += gravityY;
	playerStagePosition_.x += playerStageVelocity_.x;
	playerStagePosition_.y += playerStageVelocity_.y;

	// 周囲のブロックの内側でプレイヤーを止める。
	const float minStageX = -1.0f + playerHalfSize;
	const float maxStageX = 19.0f - playerHalfSize;
	const float minStageY = -1.0f + playerHalfSize;
	const float maxStageY = 19.0f - playerHalfSize;
	isPlayerGrounded_ = false;
	if (playerStagePosition_.x < minStageX) {
		playerStagePosition_.x = minStageX;
		isPlayerGrounded_ = playerStageVelocity_.x < 0.0f;
		playerStageVelocity_.x = 0.0f;
	} else if (playerStagePosition_.x > maxStageX) {
		playerStagePosition_.x = maxStageX;
		isPlayerGrounded_ = playerStageVelocity_.x > 0.0f;
		playerStageVelocity_.x = 0.0f;
	}
	if (playerStagePosition_.y < minStageY) {
		playerStagePosition_.y = minStageY;
		isPlayerGrounded_ = isPlayerGrounded_ || playerStageVelocity_.y < 0.0f;
		playerStageVelocity_.y = 0.0f;
	} else if (playerStagePosition_.y > maxStageY) {
		playerStagePosition_.y = maxStageY;
		isPlayerGrounded_ = isPlayerGrounded_ || playerStageVelocity_.y > 0.0f;
		playerStageVelocity_.y = 0.0f;
	}

	// プレイヤーの位置と向きをステージの回転に追従させる。
	const float playerStageCenterX = 9.0f;
	const float playerStageCenterY = 9.0f;
	const float offsetX = playerStagePosition_.x - playerStageCenterX;
	const float offsetY = playerStagePosition_.y - playerStageCenterY;
	worldTransform_.translation_ = {
		playerStageCenterX + offsetX * playerStageCosine - offsetY * playerStageSine,
		playerStageCenterY + offsetX * playerStageSine + offsetY * playerStageCosine,
		playerStagePosition_.z,
	};
	worldTransform_.rotation_.y = isPlayerSpinAroundY_ ? playerJumpSpinAngle_ : 0.0f;
	worldTransform_.rotation_.z = stageRotation_ + (isPlayerSpinAroundY_ ? 0.0f : playerJumpSpinAngle_);
	worldTransform_.matWorld_ = MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
	worldTransform_.TransferMatrix();
	}

	// 一定間隔で、ステージ内のランダムな位置にアイテムブロックを出現させる。
	if (!isGameOver_ && !isGameClear_ && !isItemBlockActive_) {
		itemSpawnTimer_ -= deltaTime;
		if (itemSpawnTimer_ <= 0.0f) {
			for (int attempt = 0; attempt < 8; ++attempt) {
				itemBlockStagePosition_ = {
					1.0f + static_cast<float>(rand() % 1600) / 100.0f,
					1.0f + static_cast<float>(rand() % 1600) / 100.0f,
					0.0f,
				};
				const float dx = itemBlockStagePosition_.x - playerStagePosition_.x;
				const float dy = itemBlockStagePosition_.y - playerStagePosition_.y;
				if (dx * dx + dy * dy >= 4.0f) break;
			}
			isItemBlockActive_ = true;
		}
	}
	if (isItemBlockActive_) {
		itemBlockTransform_.rotation_.y += 0.035f;
		itemBlockTransform_.rotation_.z += 0.025f;
		const float itemOffsetX = itemBlockStagePosition_.x - 9.0f;
		const float itemOffsetY = itemBlockStagePosition_.y - 9.0f;
		const float itemCosine = cosf(stageRotation_);
		const float itemSine = sinf(stageRotation_);
		itemBlockTransform_.translation_ = {
			9.0f + itemOffsetX * itemCosine - itemOffsetY * itemSine,
			9.0f + itemOffsetX * itemSine + itemOffsetY * itemCosine,
			itemBlockStagePosition_.z,
		};
		itemBlockTransform_.matWorld_ = MakeAffineMatrix(itemBlockTransform_.scale_, itemBlockTransform_.rotation_, itemBlockTransform_.translation_);
		itemBlockTransform_.TransferMatrix();
		const float pickupX = fabsf(playerStagePosition_.x - itemBlockStagePosition_.x);
		const float pickupY = fabsf(playerStagePosition_.y - itemBlockStagePosition_.y);
		if (pickupX < worldTransform_.scale_.x + itemBlockTransform_.scale_.x && pickupY < worldTransform_.scale_.y + itemBlockTransform_.scale_.y) {
			isItemBlockActive_ = false;
			itemSpawnTimer_ = 5.0f;
			invincibilityTimer_ = 1.5f;
		}
	}

	// 空中の赤いブロックがプレイヤーをゆっくり追いかける。
	if (isFollowHazardActive_ && !isGameOver_) {
		const float chaseX = playerStagePosition_.x - followHazardStagePosition_.x;
		const float chaseY = playerStagePosition_.y - followHazardStagePosition_.y;
		const float chaseDistance = sqrtf(chaseX * chaseX + chaseY * chaseY);
		constexpr float kFollowHazardSpeed = 0.025f;
		if (chaseDistance > 0.001f) {
			const float step = (std::min)(kFollowHazardSpeed, chaseDistance);
			followHazardStagePosition_.x += chaseX / chaseDistance * step;
			followHazardStagePosition_.y += chaseY / chaseDistance * step;
		}
	}

	// ============================================================
	// 1番 Wave
	// ============================================================

	bool isBlockBehaviorFinished = false;
	if (blockAnimation_ == BlockAnimation::Wave) {
		// 波の位置を進める
		waveTimer_ += 0.03f;

		// ブロック間の間隔
		const float waveLength = 0.35f;

		// 10個目のブロックが伸びて縮み終わる位置
		const float waveEnd = wavePreviewDelay + 9.0f * waveLength + 1.0f;

		// 最後のブロックまでWaveが完全に終了したら次の列へ
		if (waveTimer_ >= waveEnd) {
			isBlockBehaviorFinished = true;
			waveTimer_ = 0.0f;

			waveLine_ = GetPlayerSide(playerStagePosition_);
			isWaveReverse_ = (rand() % 2) != 0;
		}
	}

	// ============================================================
	// 2番 OddEven
	// ============================================================

	if (blockAnimation_ == BlockAnimation::OddEven) {
		oddEvenTimer_ += 0.03f;

		if (oddEvenTimer_ >= 2.0f * (wavePreviewDelay + 1.0f)) {
			isBlockBehaviorFinished = true;
			oddEvenTimer_ = 0.0f;

			oddEvenLine_ = GetPlayerSide(playerStagePosition_);
		}
	}

	// ============================================================
	// 3番 Random
	// ============================================================

	if (blockAnimation_ == BlockAnimation::Random) {
		randomTimer_ += 0.03f;

		if (randomTimer_ >= wavePreviewDelay + projectileTravelTime) {
			isBlockBehaviorFinished = true;
			randomTimer_ = 0.0f;
		}
	}
	// ============================================================
	// 5番 HalfFloor: 地面ブロックの左半分か右半分がせり上がる。
	// ============================================================
	if (blockAnimation_ == BlockAnimation::HalfFloor) {
		halfFloorTimer_ += 0.03f;
		if (halfFloorTimer_ >= wavePreviewDelay + 1.0f) {
			isBlockBehaviorFinished = true;
		}
	}


	const float kBlockSize = 2.0f;
	// 伸びるブロックは基準の一マス分に加えて二マス分まで伸ばす。
	constexpr float kBlockMotionScale = 2.0f;
	// 地面から11ワールド単位（ステージ高22の約半分）までせり上げる。
	constexpr float kHalfFloorMaximumScale = 6.5f;

	// ============================================================
	// ブロックA
	// ============================================================

	for (uint32_t i = 0; i < worldTransformBlocks_.size(); i++) {
		for (uint32_t j = 0; j < worldTransformBlocks_[i].size(); j++) {
			WorldTransform* worldTransformBlock = worldTransformBlocks_[i][j];

			if (!worldTransformBlock) {
				continue;
			}

			float scaleY = 1.0f;
			bool isProjectile = false;

			switch (blockAnimation_) {

			case BlockAnimation::Wave: {
				if (waveLine_ == 0) {
					const float waveLength = 0.35f;
					const float wavePosition = isWaveReverse_ ? 9.0f - j : static_cast<float>(j);
					float localTime = waveTimer_ - wavePreviewDelay - wavePosition * waveLength;

					// そのブロックのWaveが始まってから1.0になるまで
					if (localTime >= 0.0f && localTime <= 1.0f) {
						scaleY = 1.0f + kBlockMotionScale * sinf(localTime * 3.141592f);
					}
				}
				break;
			}

			case BlockAnimation::OddEven: {
				if (oddEvenLine_ == 0 && j > 0 && j + 1 < worldTransformBlocks_[i].size()) {
					if (oddEvenTimer_ >= wavePreviewDelay && oddEvenTimer_ < wavePreviewDelay + 1.0f && j % 2 == 0) {
						float localTime = oddEvenTimer_ - wavePreviewDelay;
						scaleY = 1.0f + kBlockMotionScale * sinf(localTime * 3.141592f);
					} else if (oddEvenTimer_ >= 2.0f * wavePreviewDelay + 1.0f && oddEvenTimer_ < 2.0f * (wavePreviewDelay + 1.0f) && j % 2 == 1) {
						float localTime = oddEvenTimer_ - (2.0f * wavePreviewDelay + 1.0f);
						scaleY = 1.0f + kBlockMotionScale * sinf(localTime * 3.141592f);
					}
				}
				break;
			}

			case BlockAnimation::Random: {
			if (j == static_cast<uint32_t>(randomIndices_[0]) && randomTimer_ >= wavePreviewDelay && randomTimer_ < wavePreviewDelay + projectileTravelTime) {
					scaleY = 1.01f;
					isProjectile = true;
				}
				break;
			}

			case BlockAnimation::HalfFloor: {
				const uint32_t firstIndex = isHalfFloorLeft_ ? 0u : 5u;
				if (j >= firstIndex && j < firstIndex + 5u) {
					const float localTime = halfFloorTimer_ - wavePreviewDelay;
					if (localTime >= 0.0f && localTime <= 1.0f) {
						scaleY = 1.0f + (kHalfFloorMaximumScale - 1.0f) * sinf(localTime * 3.141592f);
					}
				}
				break;
			}
			}

			worldTransformBlock->scale_.x = 1.0f;
			worldTransformBlock->scale_.y = scaleY;
			worldTransformBlock->scale_.z = 1.0f;

			const float projectileProgress = std::clamp((randomTimer_ - wavePreviewDelay) / projectileTravelTime, 0.0f, 1.0f);
			worldTransformBlock->translation_.y = isProjectile ? -2.0f + 22.0f * projectileProgress : -2.0f + (scaleY - 1.0f) * kBlockSize * 0.5f;

			worldTransformBlock->matWorld_ = MakeAffineMatrix(worldTransformBlock->scale_, worldTransformBlock->rotation_, worldTransformBlock->translation_);

			worldTransformBlock->TransferMatrix();
		}
	}

	// ============================================================
	// ブロックB
	// ============================================================

	for (uint32_t j = 0; j < blockLine1_.size(); j++) {
		WorldTransform* block = blockLine1_[j];

		if (!block) {
			continue;
		}

		float scaleY = 1.0f;
		bool isProjectile = false;

		switch (blockAnimation_) {

		case BlockAnimation::Wave: {
			if (waveLine_ == 1) {
				const float waveLength = 0.35f;
				const float wavePosition = isWaveReverse_ ? 9.0f - j : static_cast<float>(j);
				float localTime = waveTimer_ - wavePreviewDelay - wavePosition * waveLength;

				if (localTime >= 0.0f && localTime <= 1.0f) {
					scaleY = 1.0f + kBlockMotionScale * sinf(localTime * 3.141592f);
				}
			}
			break;
		}

		case BlockAnimation::OddEven: {
			if (oddEvenLine_ == 1 && j > 0 && j + 1 < blockLine1_.size()) {
				if (oddEvenTimer_ >= wavePreviewDelay && oddEvenTimer_ < wavePreviewDelay + 1.0f && j % 2 == 0) {
					float localTime = oddEvenTimer_ - wavePreviewDelay;
					scaleY = 1.0f + kBlockMotionScale * sinf(localTime * 3.141592f);
				} else if (oddEvenTimer_ >= 2.0f * wavePreviewDelay + 1.0f && oddEvenTimer_ < 2.0f * (wavePreviewDelay + 1.0f) && j % 2 == 1) {
					float localTime = oddEvenTimer_ - (2.0f * wavePreviewDelay + 1.0f);
					scaleY = 1.0f + kBlockMotionScale * sinf(localTime * 3.141592f);
				}
			}
			break;
		}

		case BlockAnimation::Random: {
			if (j == static_cast<uint32_t>(randomIndices_[1]) && randomTimer_ >= wavePreviewDelay && randomTimer_ < wavePreviewDelay + projectileTravelTime) {
				scaleY = 1.01f;
				isProjectile = true;
			}
			break;
		}

		case BlockAnimation::HalfFloor:
			break;
		}

		block->scale_.x = 1.0f;
		block->scale_.y = scaleY;
		block->scale_.z = 1.0f;

		const float projectileProgress = std::clamp((randomTimer_ - wavePreviewDelay) / projectileTravelTime, 0.0f, 1.0f);
		block->translation_.y = isProjectile ? 20.0f - 22.0f * projectileProgress : 20.0f - (scaleY - 1.0f) * kBlockSize * 0.5f;

		block->matWorld_ = MakeAffineMatrix(block->scale_, block->rotation_, block->translation_);

		block->TransferMatrix();
	}

	// ============================================================
	// ブロックC
	// ============================================================

	for (uint32_t i = 0; i < blockLine2_.size(); i++) {
		WorldTransform* block = blockLine2_[i];

		if (!block) {
			continue;
		}

		float scaleX = 1.0f;
		bool isProjectile = false;

		switch (blockAnimation_) {

		case BlockAnimation::Wave: {
			if (waveLine_ == 2) {
				const float waveLength = 0.35f;
				const float wavePosition = isWaveReverse_ ? 9.0f - i : static_cast<float>(i);
				float localTime = waveTimer_ - wavePreviewDelay - wavePosition * waveLength;

				if (localTime >= 0.0f && localTime <= 1.0f) {
					scaleX = 1.0f + kBlockMotionScale * sinf(localTime * 3.141592f);
				}
			}
			break;
		}

		case BlockAnimation::OddEven: {
			if (oddEvenLine_ == 2 && i > 0 && i + 1 < blockLine2_.size()) {
				if (oddEvenTimer_ >= wavePreviewDelay && oddEvenTimer_ < wavePreviewDelay + 1.0f && i % 2 == 0) {
					float localTime = oddEvenTimer_ - wavePreviewDelay;
					scaleX = 1.0f + kBlockMotionScale * sinf(localTime * 3.141592f);
				} else if (oddEvenTimer_ >= 2.0f * wavePreviewDelay + 1.0f && oddEvenTimer_ < 2.0f * (wavePreviewDelay + 1.0f) && i % 2 == 1) {
					float localTime = oddEvenTimer_ - (2.0f * wavePreviewDelay + 1.0f);
					scaleX = 1.0f + kBlockMotionScale * sinf(localTime * 3.141592f);
				}
			}
			break;
		}

		case BlockAnimation::Random: {
			if (i == static_cast<uint32_t>(randomIndices_[2]) && randomTimer_ >= wavePreviewDelay && randomTimer_ < wavePreviewDelay + projectileTravelTime) {
				scaleX = 1.01f;
				isProjectile = true;
			}
			break;
		}

		case BlockAnimation::HalfFloor:
			break;
		}

		block->scale_.x = scaleX;
		block->scale_.y = 1.0f;
		block->scale_.z = 1.0f;

		const float projectileProgress = std::clamp((randomTimer_ - wavePreviewDelay) / projectileTravelTime, 0.0f, 1.0f);
		block->translation_.x = isProjectile ? 20.0f - 22.0f * projectileProgress : 20.0f - (scaleX - 1.0f) * kBlockSize * 0.5f;

		block->matWorld_ = MakeAffineMatrix(block->scale_, block->rotation_, block->translation_);

		block->TransferMatrix();
	}

	// ============================================================
	// ブロックD
	// ============================================================

	for (uint32_t i = 0; i < blockLine3_.size(); i++) {
		WorldTransform* block = blockLine3_[i];

		if (!block) {
			continue;
		}

		float scaleX = 1.0f;
		bool isProjectile = false;

		switch (blockAnimation_) {

		case BlockAnimation::Wave: {
			if (waveLine_ == 3) {
				const float waveLength = 0.35f;
				const float wavePosition = isWaveReverse_ ? 9.0f - i : static_cast<float>(i);
				float localTime = waveTimer_ - wavePreviewDelay - wavePosition * waveLength;

				if (localTime >= 0.0f && localTime <= 1.0f) {
					scaleX = 1.0f + kBlockMotionScale * sinf(localTime * 3.141592f);
				}
			}
			break;
		}

		case BlockAnimation::OddEven: {
			if (oddEvenLine_ == 3 && i > 0 && i + 1 < blockLine3_.size()) {
				if (oddEvenTimer_ >= wavePreviewDelay && oddEvenTimer_ < wavePreviewDelay + 1.0f && i % 2 == 0) {
					float localTime = oddEvenTimer_ - wavePreviewDelay;
					scaleX = 1.0f + kBlockMotionScale * sinf(localTime * 3.141592f);
				} else if (oddEvenTimer_ >= 2.0f * wavePreviewDelay + 1.0f && oddEvenTimer_ < 2.0f * (wavePreviewDelay + 1.0f) && i % 2 == 1) {
					float localTime = oddEvenTimer_ - (2.0f * wavePreviewDelay + 1.0f);
					scaleX = 1.0f + kBlockMotionScale * sinf(localTime * 3.141592f);
				}
			}
			break;
		}

		case BlockAnimation::Random: {
			if (i == static_cast<uint32_t>(randomIndices_[3]) && randomTimer_ >= wavePreviewDelay && randomTimer_ < wavePreviewDelay + projectileTravelTime) {
				scaleX = 1.01f;
				isProjectile = true;
			}
			break;
		}

		case BlockAnimation::HalfFloor:
			break;
		}

		block->scale_.x = scaleX;
		block->scale_.y = 1.0f;
		block->scale_.z = 1.0f;

		const float projectileProgress = std::clamp((randomTimer_ - wavePreviewDelay) / projectileTravelTime, 0.0f, 1.0f);
		block->translation_.x = isProjectile ? -2.0f + 22.0f * projectileProgress : -2.0f + (scaleX - 1.0f) * kBlockSize * 0.5f;

		block->matWorld_ = MakeAffineMatrix(block->scale_, block->rotation_, block->translation_);

		block->TransferMatrix();
	}

	// 次に動く危険範囲を予測ブロックで表示する。
	// これは描画専用で collisionBlocks には追加しない。
	predictionCount_ = 0;
	auto AddPrediction = [&](int line, int index, int projectileSegment) {
		if (predictionCount_ >= predictionTransforms_.size()) {
			return;
		}
		WorldTransform& predictionTransform = predictionTransforms_[predictionCount_++];
		const bool isProjectile = projectileSegment >= 0;
		const float predictedScale = blockAnimation_ == BlockAnimation::HalfFloor ? kHalfFloorMaximumScale : 1.0f + kBlockMotionScale;
		if (isProjectile) {
			predictionTransform.scale_ = {0.72f, 0.72f, 1.0f};
		} else {
			predictionTransform.scale_ = line < 2 ? Vector3{1.0f, predictedScale, 1.0f} : Vector3{predictedScale, 1.0f, 1.0f};
		}
		switch (line) {
		case 0:
			predictionTransform.translation_ = {2.0f * index, isProjectile ? -2.0f + 2.0f * projectileSegment : -2.0f + (predictedScale - 1.0f) * kBlockSize * 0.5f, 0.0f};
			break;
		case 1:
			predictionTransform.translation_ = {2.0f * index, isProjectile ? 20.0f - 2.0f * projectileSegment : 18.0f, 0.0f};
			break;
		case 2:
			predictionTransform.translation_ = {isProjectile ? 20.0f - 2.0f * projectileSegment : 18.0f, 2.0f * index, 0.0f};
			break;
		case 3:
			predictionTransform.translation_ = {isProjectile ? -2.0f + 2.0f * projectileSegment : 0.0f, 2.0f * index, 0.0f};
			break;
		}
		predictionTransform.rotation_.z = stageRotation_;
		predictionTransform.matWorld_ = MakeAffineMatrix(predictionTransform.scale_, predictionTransform.rotation_, predictionTransform.translation_);
		predictionTransform.TransferMatrix();
	};
	if (blockAnimation_ == BlockAnimation::Wave && waveLine_ >= 0 && waveLine_ < 4) {
		const float waveLength = 0.35f;
		for (int index = 0; index < static_cast<int>(kBlocksPerLine); ++index) {
			const float wavePosition = isWaveReverse_ ? 9.0f - index : static_cast<float>(index);
			const float previewStart = wavePosition * waveLength;
			const float blockMoveStart = wavePreviewDelay + previewStart;
			if (waveTimer_ >= previewStart && waveTimer_ < blockMoveStart) {
				AddPrediction(waveLine_, index, -1);
			}
		}
	} else if (blockAnimation_ == BlockAnimation::OddEven && oddEvenLine_ >= 0 && oddEvenLine_ < 4) {
		if (oddEvenTimer_ < wavePreviewDelay) {
			for (int index = 2; index + 1 < static_cast<int>(kBlocksPerLine); index += 2) {
				AddPrediction(oddEvenLine_, index, -1);
			}
		} else if (oddEvenTimer_ >= wavePreviewDelay + 1.0f && oddEvenTimer_ < 2.0f * wavePreviewDelay + 1.0f) {
			for (int index = 1; index + 1 < static_cast<int>(kBlocksPerLine); index += 2) {
				AddPrediction(oddEvenLine_, index, -1);
			}
		}
	} else if (blockAnimation_ == BlockAnimation::Random && randomTimer_ < wavePreviewDelay) {
		for (int line = 0; line < 4; ++line) {
			for (int segment = 0; segment <= static_cast<int>(kBlocksPerLine) + 1; ++segment) {
				AddPrediction(line, randomIndices_[line], segment);
			}
		}
	} else if (blockAnimation_ == BlockAnimation::HalfFloor && halfFloorTimer_ < wavePreviewDelay) {
		const int firstIndex = isHalfFloorLeft_ ? 0 : 5;
		for (int index = firstIndex; index < firstIndex + 5; ++index) {
			AddPrediction(0, index, -1);
		}
	}

	// ステージ座標でプレイヤーと全ブロックのAABBを判定し、重なりを解消する。
	// ブロックの伸縮後のscaleを使うため、アニメーション中も当たり判定が一致する。
	const float stageCenterX = 9.0f;
	const float stageCenterY = 9.0f;
	const float cosine = cosf(stageRotation_);
	const float sine = sinf(stageRotation_);
	if (!isGameOver_) {
	const float playerHalfWidth = worldTransform_.scale_.x;
	const float playerHalfHeight = worldTransform_.scale_.y;
	std::vector<WorldTransform*> collisionBlocks;
	for (const std::vector<WorldTransform*>& line : worldTransformBlocks_) {
		collisionBlocks.insert(collisionBlocks.end(), line.begin(), line.end());
	}
	collisionBlocks.insert(collisionBlocks.end(), blockLine1_.begin(), blockLine1_.end());
	collisionBlocks.insert(collisionBlocks.end(), blockLine2_.begin(), blockLine2_.end());
	collisionBlocks.insert(collisionBlocks.end(), blockLine3_.begin(), blockLine3_.end());
	// 角で複数ブロックが重なった場合も解消できるよう、全ブロックを数回走査する。
	for (int pass = 0; pass < 3; ++pass) {
		for (WorldTransform* block : collisionBlocks) {
			if (!block) {
				continue;
			}
			const float halfWidth = fabsf(block->scale_.x);
			const float halfHeight = fabsf(block->scale_.y);
			const float deltaX = playerStagePosition_.x - block->translation_.x;
			const float deltaY = playerStagePosition_.y - block->translation_.y;
			const float overlapX = playerHalfWidth + halfWidth - fabsf(deltaX);
			const float overlapY = playerHalfHeight + halfHeight - fabsf(deltaY);
			if (overlapX <= 0.0f || overlapY <= 0.0f) {
				continue;
			}
			const bool isMovingHazard = block->scale_.x > 1.001f || block->scale_.y > 1.001f;
			if (isMovingHazard && playerDamageTimer_ <= 0.0f && invincibilityTimer_ <= 0.0f) {
				StartPlayerDeath();
				return;
			}

			if (overlapX < overlapY) {
				const float normalX = deltaX >= 0.0f ? 1.0f : -1.0f;
				playerStagePosition_.x += normalX * overlapX;
				if (playerStageVelocity_.x * normalX < 0.0f) {
					playerStageVelocity_.x = 0.0f;
				}
				if (normalX * gravityX < 0.0f) {
					isPlayerGrounded_ = true;
				}
			} else {
				const float normalY = deltaY >= 0.0f ? 1.0f : -1.0f;
				playerStagePosition_.y += normalY * overlapY;
				if (playerStageVelocity_.y * normalY < 0.0f) {
					playerStageVelocity_.y = 0.0f;
				}
				// 重力と反対向きの面に押し戻された場合は接地扱いにする。
				if (normalY * gravityY < 0.0f) {
					isPlayerGrounded_ = true;
				}
			}
		}
	}
	// 追従ブロックとの接触も攻撃判定にする。
	if (isFollowHazardActive_ && !isGameOver_ && deathTimer_ < 0.0f && invincibilityTimer_ <= 0.0f) {
		const float overlapX = worldTransform_.scale_.x + followHazardTransform_.scale_.x - fabsf(playerStagePosition_.x - followHazardStagePosition_.x);
		const float overlapY = worldTransform_.scale_.y + followHazardTransform_.scale_.y - fabsf(playerStagePosition_.y - followHazardStagePosition_.y);
		if (overlapX > 0.0f && overlapY > 0.0f) {
			StartPlayerDeath();
		}
	}
	if (isPlayerGrounded_) {
		playerJumpCount_ = 0;
	}

	// 押し戻し後の位置を描画用ワールド変換にも反映する。
	const float correctedOffsetX = playerStagePosition_.x - stageCenterX;
	const float correctedOffsetY = playerStagePosition_.y - stageCenterY;
	worldTransform_.translation_ = {
		stageCenterX + correctedOffsetX * cosine - correctedOffsetY * sine,
		stageCenterY + correctedOffsetX * sine + correctedOffsetY * cosine,
		playerStagePosition_.z,
	};
	worldTransform_.matWorld_ = MakeAffineMatrix(worldTransform_.scale_, worldTransform_.rotation_, worldTransform_.translation_);
	worldTransform_.TransferMatrix();
	if (didPlayerJumpThisFrame) {
		SpawnDustPuff(worldTransform_.translation_, 10, 1.0f);
	} else if (!wasPlayerGrounded && isPlayerGrounded_) {
		SpawnDustPuff(worldTransform_.translation_, 14, 1.3f);
	}
	if (isPlayerGrounded_ && moveDirection != 0.0f) {
		dustEmissionTimer_ += 1.0f / 60.0f;
		if (dustEmissionTimer_ >= 0.075f) {
			dustEmissionTimer_ = 0.0f;
			for (DustParticle& particle : dustParticles_) {
				if (particle.life > 0.0f) continue;
				particle.transform.Initialize();
				particle.transform.translation_ = {
					worldTransform_.translation_.x - playerFacingDirection_ * 0.62f,
					worldTransform_.translation_.y - 0.18f,
					worldTransform_.translation_.z - 0.2f,
				};
				const float sideDrift = (static_cast<float>(rand() % 101) / 100.0f - 0.5f) * 0.025f;
				particle.velocity = {-playerFacingDirection_ * (0.012f + static_cast<float>(rand() % 10) * 0.001f) + sideDrift,
					0.018f + static_cast<float>(rand() % 10) * 0.002f, 0.0f};
				particle.maxLife = 0.38f + static_cast<float>(rand() % 20) * 0.01f;
				particle.life = particle.maxLife;
				const float size = 0.06f + static_cast<float>(rand() % 6) * 0.01f;
				particle.transform.scale_ = {size, size, size};
				particle.transform.matWorld_ = MakeAffineMatrix(particle.transform.scale_, particle.transform.rotation_, particle.transform.translation_);
				particle.transform.TransferMatrix();
				break;
			}
		}
	} else {
		dustEmissionTimer_ = 0.0f;
	}
	}

	// 各辺のブロックをステージ中心のまわりに回転させる。
	// 上のアニメーション処理が毎フレーム各ブロックの基準位置を設定するため、
	// 回転は描画用の行列を作る最後に適用する。
	auto ApplyStageRotation = [&](WorldTransform* block) {
		if (!block) {
			return;
		}
		const float offsetX = block->translation_.x - stageCenterX;
		const float offsetY = block->translation_.y - stageCenterY;
		Vector3 rotatedTranslation = {
			stageCenterX + offsetX * cosine - offsetY * sine,
			stageCenterY + offsetX * sine + offsetY * cosine,
			block->translation_.z,
		};
		Vector3 rotatedRotation = block->rotation_;
		rotatedRotation.z += stageRotation_;
		block->matWorld_ = MakeAffineMatrix(block->scale_, rotatedRotation, rotatedTranslation);
		block->TransferMatrix();
	};
	for (const std::vector<WorldTransform*>& line : worldTransformBlocks_) {
		for (WorldTransform* block : line) {
			ApplyStageRotation(block);
		}
	}
	for (WorldTransform* block : blockLine1_) {
		ApplyStageRotation(block);
	}
	for (WorldTransform* block : blockLine2_) {
		ApplyStageRotation(block);
	}
	for (WorldTransform* block : blockLine3_) {
		ApplyStageRotation(block);
	}
	// 判定に使う追従座標を描画用トランスフォームにも反映してから回転させる。
	followHazardTransform_.translation_ = followHazardStagePosition_;
	ApplyStageRotation(&followHazardTransform_);
	for (size_t i = 0; i < predictionCount_; ++i) {
		WorldTransform& predictionTransform = predictionTransforms_[i];
		const float predictionOffsetX = predictionTransform.translation_.x - stageCenterX;
		const float predictionOffsetY = predictionTransform.translation_.y - stageCenterY;
		predictionTransform.translation_ = {
			stageCenterX + predictionOffsetX * cosine - predictionOffsetY * sine,
			stageCenterY + predictionOffsetX * sine + predictionOffsetY * cosine,
			predictionTransform.translation_.z,
		};
		predictionTransform.matWorld_ = MakeAffineMatrix(predictionTransform.scale_, predictionTransform.rotation_, predictionTransform.translation_);
		predictionTransform.TransferMatrix();
	}

	// ============================================================
	// アニメーション変更
	// ============================================================

	if (!isGameOver_ && !isStageRotating_ && isBlockBehaviorFinished) {
		static constexpr std::array<std::array<BlockAnimation, 3>, 3> gimmickSequences = {{
			{{BlockAnimation::Wave, BlockAnimation::OddEven, BlockAnimation::Random}},
			{{BlockAnimation::Wave, BlockAnimation::HalfFloor, BlockAnimation::Random}},
			{{BlockAnimation::Wave, BlockAnimation::OddEven, BlockAnimation::Wave}},
		}};
		static constexpr std::array<int, 3> gimmickSequenceLengths = {3, 3, 2};
		const int sequenceLength = gimmickSequenceLengths[gimmickSchedulePhase_];
		gimmickScheduleStep_ = (gimmickScheduleStep_ + 1) % sequenceLength;
		blockAnimation_ = gimmickSequences[gimmickSchedulePhase_][gimmickScheduleStep_];
		waveTimer_ = 0.0f;
		waveLine_ = GetPlayerSide(playerStagePosition_);
		isWaveReverse_ = (rand() % 2) != 0;
		oddEvenTimer_ = 0.0f;
		oddEvenLine_ = GetPlayerSide(playerStagePosition_);
		randomTimer_ = 0.0f;
		randomIndices_ = GenerateProjectileIndices();
		halfFloorTimer_ = 0.0f;
		if (blockAnimation_ == BlockAnimation::HalfFloor) {
			isHalfFloorLeft_ = (rand() % 2) == 0;
		}
	}
}

// 描画
void GameScene::Draw() {
	DirectXCommon* dxCommon = DirectXCommon::GetInstance();

	Model::PreDraw(dxCommon->GetCommandList());
	if (skySphere_) {
		skySphere_->Draw(skySphereTransform_, camera_, skyTexture_);
	}
	// シーン遷移中はステージのブロックを隠し、スタートカウントダウン開始時に表示する。
	if (!isStartCountdownReady_) {
		Model::PostDraw();
		return;
	}
	auto DrawBlock = [&](WorldTransform* block) {
		if (!block || !modelBlock_) {
			return;
		}
		const bool isMoving = block->scale_.x > 1.001f || block->scale_.y > 1.001f;
		modelBlock_->Draw(*block, camera_, isMoving ? &hazardBlockColor_ : nullptr);
	};

	// プレイヤー描画
	const bool isInvincibilityBlinkVisible = invincibilityTimer_ <= 0.0f || invincibilityTimer_ > kInvincibilityBlinkDuration || static_cast<int>(invincibilityTimer_ * 12.0f) % 2 == 0;
	const bool isPlayerVisible = deathTimer_ < 0.0f && (playerDamageTimer_ <= 0.0f || static_cast<int>(playerDamageTimer_ * 10.0f) % 2 == 0) && isInvincibilityBlinkVisible;
	if (modelBlock_ && isPlayerVisible) {
		const ObjectColor* playerColor = invincibilityTimer_ > 0.0f ? &playerInvincibleColor_ : (lowGravityTimer_ > 0.0f ? &playerLowGravityColor_ : nullptr);
		modelBlock_->Draw(worldTransform_, camera_, playerColor);
	}
	if (isItemBlockActive_ && modelBlock_) {
		modelBlock_->Draw(itemBlockTransform_, camera_, &itemBlockColor_);
	}
	if (isFollowHazardActive_ && modelBlock_) {
		modelBlock_->Draw(followHazardTransform_, camera_, &hazardBlockColor_);
	}
	for (const BurstParticle& particle : burstParticles_) {
		if (particle.life > 0.0f && modelBlock_) modelBlock_->Draw(particle.transform, camera_, &hazardBlockColor_);
	}
	if (modelDust_) {
		for (const DustParticle& particle : dustParticles_) {
			if (particle.life <= 0.0f) continue;
			const float alpha = 0.72f * std::clamp(particle.life / particle.maxLife, 0.0f, 1.0f);
			dustParticleColor_.SetColor({0.78f, 0.64f, 0.43f, alpha});
			modelDust_->Draw(particle.transform, camera_, &dustParticleColor_);
		}
	}

	// ブロックA描画
	for (std::vector<WorldTransform*>& worldTransformBlockLine : worldTransformBlocks_) {
		for (WorldTransform* worldTransformBlock : worldTransformBlockLine) {
			if (!worldTransformBlock) {
				continue;
			}

			DrawBlock(worldTransformBlock);
		}
	}

	// 追加ブロック列を描画
	DrawBlocks(blockLine1_, DrawBlock);
	DrawBlocks(blockLine2_, DrawBlock);
	DrawBlocks(blockLine3_, DrawBlock);
	if (modelPrediction_) {
		for (size_t i = 0; i < predictionCount_; ++i) {
			modelPrediction_->Draw(predictionTransforms_[i], camera_);
		}
	}
	Model::PostDraw();
	// HUDのパネルと枠をスプライトで描き、タイム数字には暗色の縁取りを重ねる。
	auto drawRect = [](Sprite* sprite, float x, float y, float width, float height, const Vector4& color) {
		if (!sprite) return;
		sprite->SetPosition({x, y});
		sprite->SetSize({width, height});
		sprite->SetColor(color);
		sprite->Draw();
	};
	auto drawLabel = [](Sprite* sprite, float x, float y, const Vector2& size, const Vector4& color, bool useShadow = true) {
		if (!sprite) return;
		sprite->SetSize(size);
		if (useShadow) {
			sprite->SetPosition({x + 2.0f, y + 2.0f});
			sprite->SetColor({0.02f, 0.012f, 0.006f, 0.82f});
			sprite->Draw();
		}
		sprite->SetPosition({x, y});
		sprite->SetColor(color);
		sprite->Draw();
	};
	Sprite::PreDraw(dxCommon->GetCommandList());
	const Vector4 panelColor = {0.035f, 0.025f, 0.018f, 0.94f};
	const Vector4 frameColor = {1.0f, 0.53f, 0.13f, 1.0f};
	const Vector4 textColor = {1.0f, 0.92f, 0.78f, 1.0f};
	const Vector4 accentColor = {1.0f, 0.58f, 0.19f, 1.0f};
	constexpr float timerFrameCenterX = 640.0f;
	constexpr float timerFrameY = 6.0f;
	constexpr float timerFrameWidth = 176.0f;
	constexpr float timerFrameHeight = 100.0f;
	constexpr float timerFrameThickness = 3.0f;
	const float timerFrameLeft = timerFrameCenterX - timerFrameWidth * 0.5f;
	const Vector2 timeLabelSize = uiTextSprites_[1] ? uiTextSprites_[1]->GetSize() : Vector2{0.0f, 0.0f};
	float timerDigitHeight = 0.0f;
	for (Sprite* digit : timerDigitSprites_) {
		if (digit) timerDigitHeight = (std::max)(timerDigitHeight, digit->GetSize().y);
	}
	constexpr float timerLabelDigitGap = 6.0f;
	const float timerContentHeight = timeLabelSize.y + timerLabelDigitGap + timerDigitHeight;
	const float timerContentTop = timerFrameY + (timerFrameHeight - timerContentHeight) * 0.5f;
	const float timerDigitsY = timerContentTop + timeLabelSize.y + timerLabelDigitGap;
	if (!isStartCountdownActive_ && !isGameOver_) {
		drawRect(timerFrameSprites_[0], timerFrameLeft, timerFrameY, timerFrameWidth, timerFrameHeight, panelColor);
		drawRect(timerFrameSprites_[1], timerFrameLeft, timerFrameY, timerFrameWidth, timerFrameThickness, frameColor);
		drawRect(timerFrameSprites_[2], timerFrameLeft, timerFrameY + timerFrameHeight - timerFrameThickness, timerFrameWidth, timerFrameThickness, frameColor);
		drawRect(timerFrameSprites_[3], timerFrameLeft, timerFrameY, timerFrameThickness, timerFrameHeight, frameColor);
		drawRect(timerFrameSprites_[4], timerFrameLeft + timerFrameWidth - timerFrameThickness, timerFrameY, timerFrameThickness, timerFrameHeight, frameColor);
	}
	if (!isStartCountdownActive_ && !isGameOver_) {
		const int seconds = static_cast<int>(ceilf(gameTimer_));
		const int digits[] = {seconds / 10, seconds % 10};
		constexpr float digitGap = 8.0f;
		float digitGroupWidth = 0.0f;
		for (size_t i = 0; i < timerDigitSprites_.size(); ++i) {
			if (timerDigitSprites_[i]) {
				digitGroupWidth += timerDigitSprites_[i]->GetSize().x;
				if (i + 1 < timerDigitSprites_.size()) digitGroupWidth += digitGap;
			}
		}
		// 数字画像の文字は各128pxセルの左寄りに収まるため、表示字形を箱の中央へ補正する。
		constexpr float digitAtlasCenterCorrection = 11.0f;
		float digitX = timerFrameCenterX + digitAtlasCenterCorrection - digitGroupWidth * 0.5f;
		for (size_t i = 0; i < timerDigitSprites_.size(); ++i) {
			Sprite* digit = timerDigitSprites_[i];
			if (!digit) continue;
			digit->SetTextureRect({static_cast<float>(digits[i]) * 128.0f, 0.0f}, {128.0f, 160.0f});
			const Vector2 digitSize = digit->GetSize();
			const Vector2 position = {digitX, timerDigitsY};
			digit->SetColor({0.035f, 0.045f, 0.075f, 1.0f});
			for (const Vector2 offset : {Vector2{-2.0f, 0.0f}, Vector2{2.0f, 0.0f}, Vector2{0.0f, -2.0f}, Vector2{0.0f, 2.0f}, Vector2{-1.5f, -1.5f}, Vector2{1.5f, -1.5f}, Vector2{-1.5f, 1.5f}, Vector2{1.5f, 1.5f}}) {
				digit->SetPosition({position.x + offset.x, position.y + offset.y});
				digit->Draw();
			}
			digit->SetColor({1.0f, 1.0f, 1.0f, 1.0f});
			digit->SetPosition(position);
			digit->Draw();
			digitX += digitSize.x + digitGap;
		}
	}
	if (!isStartCountdownActive_ && !isGameOver_) {
		Sprite* timeLabel = uiTextSprites_[1];
		if (timeLabel) {
			drawLabel(timeLabel, timerFrameCenterX - timeLabelSize.x * 0.5f, timerContentTop, timeLabelSize, accentColor);
		}
	}
	if (!isStartCountdownActive_ && !isGameOver_ && !isGameClear_) {
		constexpr float cooldownX = 36.0f;
		constexpr float cooldownY = 650.0f;
		constexpr float cooldownBarWidth = 236.0f;
		constexpr float cooldownBarHeight = 16.0f;
		constexpr float cooldownFrameThickness = 2.0f;
		const float cooldownProgress = lowGravityTimer_ > 0.0f ? 1.0f : std::clamp(1.0f - lowGravityCooldownTimer_ / kLowGravityCooldownDuration, 0.0f, 1.0f);
		const Vector4 cooldownColor = lowGravityTimer_ > 0.0f ? Vector4{0.12f, 0.32f, 1.0f, 1.0f} : (lowGravityCooldownTimer_ <= 0.0f ? Vector4{0.3f, 0.95f, 0.55f, 1.0f} : Vector4{0.18f, 0.55f, 1.0f, 1.0f});
		drawRect(timerBarBackgroundSprite_, cooldownX, cooldownY, cooldownBarWidth, cooldownBarHeight, panelColor);
		drawRect(timerBarSprite_, cooldownX + cooldownFrameThickness, cooldownY + cooldownFrameThickness,
			(cooldownBarWidth - cooldownFrameThickness * 2.0f) * cooldownProgress,
			cooldownBarHeight - cooldownFrameThickness * 2.0f, cooldownColor);
		drawRect(timerFrameSprites_[1], cooldownX, cooldownY, cooldownBarWidth, cooldownFrameThickness, frameColor);
		drawRect(timerFrameSprites_[2], cooldownX, cooldownY + cooldownBarHeight - cooldownFrameThickness, cooldownBarWidth, cooldownFrameThickness, frameColor);
		drawRect(timerFrameSprites_[3], cooldownX, cooldownY, cooldownFrameThickness, cooldownBarHeight, frameColor);
		drawRect(timerFrameSprites_[4], cooldownX + cooldownBarWidth - cooldownFrameThickness, cooldownY, cooldownFrameThickness, cooldownBarHeight, frameColor);

	}
	if (!isStartCountdownActive_ && !isGameOver_ && !isGameClear_) {
		constexpr float menuHintX = 36.0f;
		constexpr float menuHintY = 28.0f;
		constexpr float menuHintWidth = 158.0f;
		constexpr float menuHintHeight = 46.0f;
		constexpr float menuHintFrameThickness = 3.0f;
		drawRect(menuHintSprites_[0], menuHintX, menuHintY, menuHintWidth, menuHintHeight, panelColor);
		drawRect(menuHintSprites_[1], menuHintX, menuHintY, menuHintWidth, menuHintFrameThickness, frameColor);
		drawRect(menuHintSprites_[2], menuHintX, menuHintY + menuHintHeight - menuHintFrameThickness, menuHintWidth, menuHintFrameThickness, frameColor);
		drawRect(menuHintSprites_[3], menuHintX, menuHintY, menuHintFrameThickness, menuHintHeight, frameColor);
		drawRect(menuHintSprites_[4], menuHintX + menuHintWidth - menuHintFrameThickness, menuHintY, menuHintFrameThickness, menuHintHeight, frameColor);
		drawLabel(uiTextSprites_[0], 42.0f, 34.0f, {146.0f, 34.0f}, textColor);
	}
	if (isPaused_) {
		if (gameOverDimSprite_) {
			gameOverDimSprite_->SetColor({0.015f, 0.008f, 0.003f, 0.72f});
			gameOverDimSprite_->Draw();
		}
		const Vector4 pausePanel = {0.035f, 0.025f, 0.018f, 0.99f};
		drawRect(pauseMenuSprites_[0], 340.0f, 60.0f, 600.0f, 600.0f, pausePanel);
		drawRect(pauseMenuSprites_[1], 340.0f, 60.0f, 600.0f, 4.0f, frameColor);
		drawRect(pauseMenuSprites_[2], 340.0f, 656.0f, 600.0f, 4.0f, frameColor);
		drawRect(pauseMenuSprites_[3], 340.0f, 60.0f, 4.0f, 600.0f, frameColor);
		drawRect(pauseMenuSprites_[4], 936.0f, 60.0f, 4.0f, 600.0f, frameColor);
		drawRect(pauseMenuSprites_[5], 490.0f, 350.0f + pauseMenuSelection_ * 60.0f, 300.0f, 48.0f, {0.75f, 0.31f, 0.065f, 1.0f});
		Sprite* pauseTitleLabel = uiTextSprites_[2];
		if (pauseTitleLabel) {
			const Vector2 labelSize = pauseTitleLabel->GetSize();
			const float pausePanelCenterX = 340.0f + 600.0f * 0.5f;
			drawLabel(pauseTitleLabel, pausePanelCenterX - labelSize.x * 0.5f, 88.0f, labelSize, textColor);
		}
		if (gameControlsSprite_) {
			gameControlsSprite_->SetPosition({420.0f, 165.0f});
			gameControlsSprite_->SetColor(textColor);
			gameControlsSprite_->Draw();
		}
		const float rowTextX = 530.0f;
		const float rowTextY[] = {358.0f, 418.0f, 478.0f};
		const Vector2 rowTextSizes[] = {{120.0f, 32.0f}, {100.0f, 32.0f}, {100.0f, 32.0f}};
		for (int item = 0; item < 3; ++item) {
			const Vector4 rowTextColor = item == pauseMenuSelection_ ? Vector4{1.0f, 1.0f, 1.0f, 1.0f} : textColor;
			drawLabel(uiTextSprites_[3 + item], rowTextX, rowTextY[item], rowTextSizes[item], rowTextColor);
		}
		drawLabel(uiTextSprites_[6], 460.0f, 555.0f, {360.0f, 28.0f}, accentColor);
	}
	Sprite::PostDraw();
	if (isGameClear_) {
		Sprite::PreDraw(dxCommon->GetCommandList());
		if (gameOverDimSprite_) {
			gameOverDimSprite_->SetColor({0.0f, 0.0f, 0.0f, 0.42f});
			gameOverDimSprite_->Draw();
		}
		for (ConfettiPiece& piece : clearConfetti_) {
			if (piece.sprite && piece.life > 0.0f) {
				piece.sprite->SetPosition({piece.x, piece.y});
				piece.sprite->SetRotation(piece.rotation);
				piece.sprite->SetColor({piece.color.x, piece.color.y, piece.color.z, piece.color.w * (std::min)(piece.life, 1.0f)});
				piece.sprite->Draw();
			}
		}
		for (ConfettiPiece& piece : clearRainConfetti_) {
			if (piece.sprite && piece.life >= 0.0f) {
				piece.sprite->SetPosition({piece.x, piece.y});
				piece.sprite->SetRotation(piece.rotation);
				piece.sprite->Draw();
			}
		}
		if (gameClearSprite_) {
			const float clearBob = 8.0f * std::sin(gameClearTimer_ * 2.0943951f);
			gameClearSprite_->SetPosition({349.5f, 266.5f + clearBob});
			gameClearSprite_->Draw();
		}
		Sprite::PostDraw();
		return;
	}
	if (isGameOver_) {
		Sprite::PreDraw(dxCommon->GetCommandList());
		// 背景を暗くし、元のフレーム付きゲームオーバー画像を上部へ表示する。
		const float dimAlpha = std::clamp((gameOverTimer_ - 0.45f) / 1.4f, 0.0f, 1.0f) * 0.42f;
		const float textAlpha = std::clamp((gameOverTimer_ - 0.45f) / 1.4f, 0.0f, 1.0f);
		if (gameOverDimSprite_) {
			gameOverDimSprite_->SetColor({0.0f, 0.0f, 0.0f, dimAlpha});
			gameOverDimSprite_->Draw();
		}
		if (gameOverSprite_) {
			// 表示後の待機中だけ、中央位置を保ったまま上下にゆっくり揺らす。
			const float idleTime = gameOverTimer_ > 1.85f ? gameOverTimer_ - 1.85f : 0.0f;
			const float verticalOffset = 8.0f * std::sin(idleTime * 2.0943951f);
			const Vector2 titleSize = gameOverSprite_->GetSize();
			gameOverSprite_->SetPosition({(1280.0f - titleSize.x) * 0.5f, 140.0f + verticalOffset});
			gameOverSprite_->SetColor({1.0f, 0.92f, 0.78f, textAlpha});
			gameOverSprite_->Draw();
		}
		auto drawBlinkingPrompt = [](Sprite* sprite, float x, float y, float alpha) {
			if (!sprite) return;
			sprite->SetPosition({x + 2.0f, y + 2.0f});
			sprite->SetColor({0.06f, 0.025f, 0.008f, alpha * 0.85f});
			sprite->Draw();
			sprite->SetPosition({x, y});
			sprite->SetColor({1.0f, 0.58f, 0.19f, alpha});
			sprite->Draw();
		};
		const float promptGap = 40.0f;
		const float retryWidth = gameOverRetrySprite_ ? gameOverRetrySprite_->GetSize().x : 0.0f;
		const float titleWidth = gameOverTitleOptionSprite_ ? gameOverTitleOptionSprite_->GetSize().x : 0.0f;
		const float promptStartX = 640.0f - (retryWidth + promptGap + titleWidth) * 0.5f;
		const float promptBlink = 0.22f + 0.78f * (0.5f + 0.5f * std::sin(gameOverTimer_ * 5.2f));
		drawBlinkingPrompt(gameOverRetrySprite_, promptStartX, 425.0f, textAlpha * promptBlink);
		drawBlinkingPrompt(gameOverTitleOptionSprite_, promptStartX + retryWidth + promptGap, 425.0f, textAlpha * promptBlink);
		Sprite::PostDraw();
		return;
	}
	if (!isStartCountdownReady_ || !isStartCountdownActive_) {
		return;
	}

	// タイトルロゴに合わせた太字フォントの透過画像を表示する。
	const int countdownNumber = 3 - static_cast<int>(startCountdownTimer_);
	const bool isStartText = startCountdownTimer_ >= 3.0f;
	const float phaseTime = isStartText ? startCountdownTimer_ - 3.0f : startCountdownTimer_ - floorf(startCountdownTimer_);
	const float pulse = 1.0f + 0.18f * (1.0f - std::clamp(phaseTime / 0.25f, 0.0f, 1.0f));
	const int spriteIndex = isStartText ? 3 : 3 - countdownNumber;
	Sprite* countdownSprite = startCountdownSprites_[spriteIndex];
	if (!countdownSprite) {
		return;
	}
	const Vector2 baseSize = isStartText ? Vector2{800.0f, 245.0f} : Vector2{280.0f, 280.0f};
	const float startProgress = std::clamp(phaseTime / 0.7f, 0.0f, 1.0f);
	const float startPop = phaseTime < 0.18f ? 1.34f - 0.34f * (phaseTime / 0.18f) : 1.0f + 0.025f * sinf((phaseTime - 0.18f) * 12.56637f);
	const float displayScale = isStartText ? startPop : pulse;
	const Vector2 size = {baseSize.x * displayScale, baseSize.y * displayScale};
	countdownSprite->SetSize(size);
	countdownSprite->SetPosition({(1280.0f - size.x) * 0.5f, (720.0f - size.y) * 0.5f});
	// 背景は透過PNG、文字も少し透かしてプレイ画面を見えるようにする。
	countdownSprite->SetColor({1.0f, 1.0f, 1.0f, isStartText ? 0.9f : 0.72f});
	Sprite::PreDraw(DirectXCommon::GetInstance()->GetCommandList());
	if (isStartText && startCountdownGlowSprite_) {
		const Vector2 glowSize = {size.x * 1.08f, size.y * 1.08f};
		startCountdownGlowSprite_->SetSize(glowSize);
		startCountdownGlowSprite_->SetPosition({(1280.0f - glowSize.x) * 0.5f, (720.0f - glowSize.y) * 0.5f});
		startCountdownGlowSprite_->SetColor({1.0f, 0.58f, 0.2f, 0.32f * (1.0f - startProgress)});
		startCountdownGlowSprite_->Draw();
	}
	countdownSprite->Draw();
	Sprite::PostDraw();
}

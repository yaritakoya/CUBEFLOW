#pragma once
#include "KamataEngine.h"
#include <array>
#include <vector>

using namespace KamataEngine;

// ゲームシーン
class GameScene {
public:
	enum class BlockAnimation { Wave, OddEven, Random, HalfFloor };

	~GameScene();

	// 初期化
	void Initialize();

	// 更新
	void Update();

	// 画面遷移が完了した時点で開始演出を始める。
	void BeginStartCountdown();
	bool IsStartCountdownComplete() const { return isStartCountdownReady_ && !isStartCountdownActive_; }
	bool IsReturnToTitleRequested() const { return isReturnToTitleRequested_; }
	bool IsRetryRequested() const { return isRetryRequested_; }

	// 描画
	void Draw();

	// ブロック用のワールドトランスフォーム
	std::vector<std::vector<WorldTransform*>> worldTransformBlocks_;

private:
	// 3Dモデルデータ
	Model* skySphere_ = nullptr;
	uint32_t skyTexture_ = 0;
	WorldTransform skySphereTransform_;
	Model* modelBlock_ = nullptr;
	Model* modelPrediction_ = nullptr;
	Model* modelDust_ = nullptr;
	ObjectColor hazardBlockColor_;
	ObjectColor dustParticleColor_;
	ObjectColor itemBlockColor_;
	ObjectColor playerInvincibleColor_;
	ObjectColor playerLowGravityColor_;
	WorldTransform itemBlockTransform_;
	Vector3 itemBlockStagePosition_ = {};
	bool isItemBlockActive_ = false;
	float itemSpawnTimer_ = 0.0f;
	float invincibilityTimer_ = 0.0f;
	float lowGravityTimer_ = 0.0f;
	float lowGravityCooldownTimer_ = 0.0f;
	float playerDamageTimer_ = 0.0f;
	struct BurstParticle {
		WorldTransform transform;
		Vector3 velocity{};
		float life = 0.0f;
	};
	std::array<BurstParticle, 24> burstParticles_{};
	struct DustParticle {
		WorldTransform transform;
		Vector3 velocity{};
		float life = 0.0f;
		float maxLife = 0.0f;
	};
	std::array<DustParticle, 32> dustParticles_{};
	float dustEmissionTimer_ = 0.0f;
	float deathTimer_ = -1.0f;
	bool isGameOver_ = false;
	bool isGameClear_ = false;
	float gameClearTimer_ = 0.0f;
	float gameTimer_ = 30.0f;
	std::array<Sprite*, 2> timerDigitSprites_{};
	float gameOverTimer_ = 0.0f;
	bool isReturnToTitleRequested_ = false;
	bool isRetryRequested_ = false;
	bool isPaused_ = false;
	int pauseMenuSelection_ = 0;
	Sprite* gameOverSprite_ = nullptr;
	Sprite* gameOverRetrySprite_ = nullptr;
	Sprite* gameOverTitleOptionSprite_ = nullptr;
	Sprite* gameClearSprite_ = nullptr;
	struct ConfettiPiece {
		Sprite* sprite = nullptr;
		float x = 0.0f;
		float y = 0.0f;
		float velocityX = 0.0f;
		float velocityY = 0.0f;
		float rotation = 0.0f;
		float rotationSpeed = 0.0f;
		float life = 0.0f;
		Vector4 color{1.0f, 1.0f, 1.0f, 1.0f};
	};
	std::array<ConfettiPiece, 96> clearConfetti_{};
	std::array<ConfettiPiece, 48> clearRainConfetti_{};
	Sprite* gameOverDimSprite_ = nullptr;
	std::array<Sprite*, 5> timerFrameSprites_{};
	std::array<Sprite*, 5> menuHintSprites_{};
	std::array<Sprite*, 6> pauseMenuSprites_{};
	std::array<Sprite*, 7> uiTextSprites_{};
	Sprite* gameControlsSprite_ = nullptr;
	Sprite* timerBarBackgroundSprite_ = nullptr;
	Sprite* timerBarSprite_ = nullptr;
	std::array<WorldTransform, 48> predictionTransforms_{};
	size_t predictionCount_ = 0;

	// ワールドトランスフォーム
	WorldTransform worldTransform_;
	WorldTransform followHazardTransform_;
	Vector3 followHazardStagePosition_ = {9.0f, 16.0f, 0.0f};
	bool isFollowHazardActive_ = false;
	Vector3 playerStagePosition_ = {9.0f, 9.0f, 0.0f};
	Vector3 playerStageVelocity_ = {};
	bool isPlayerGrounded_ = false;
	int playerJumpCount_ = 0;
	bool isPlayerJumpSpinning_ = false;
	bool isPlayerSpinAroundY_ = false;
	float playerJumpSpinAngle_ = 0.0f;
	float playerFacingDirection_ = 1.0f;
	float playerJumpSpinDirection_ = 1.0f;

	// カメラ
	Camera camera_;

	// デバックカメラ有効
	bool isDebugCameraActive_ = false;

	// デバックカメラの生成
	DebugCamera* debugCamera_ = nullptr;

	// アニメーションの種類
	BlockAnimation blockAnimation_ = BlockAnimation::Wave;
	int gimmickSchedulePhase_ = 0;
	int gimmickScheduleStep_ = 0;
	bool isWaveReverse_ = false;

	// アニメーションタイマー
	float animationTimer_ = 0.0f;
	// 開始演出中はゲームの更新を止める。
	float startCountdownTimer_ = 0.0f;
	bool isStartCountdownActive_ = true;
	bool isStartCountdownReady_ = false;
	std::array<Sprite*, 4> startCountdownSprites_{};
	Sprite* startCountdownGlowSprite_ = nullptr;

	// ステージ回転（Z軸まわり、ラジアン）
	float stageRotation_ = 0.0f;
	float targetStageRotation_ = 0.0f;
	float playerGravityStageRotation_ = 0.0f;
	bool isStageRotating_ = false;

	// ランダムアニメーション用のタイマー
	float randomTimer_ = 0.0f;
	float halfFloorTimer_ = 0.0f;
	bool isHalfFloorLeft_ = true;

	// ランダムで動かすブロックの番号
	std::array<int, 4> randomIndices_{};
	void Release();
	void StartPlayerDeath();
	void StartClearConfetti();
	void SpawnDustPuff(const Vector3& position, size_t particleCount, float strength);

	// 2番のアニメーションで動かすブロックの列
	int oddEvenLine_ = 0;

	// 2番のアニメーション用タイマー
	float oddEvenTimer_ = 0.0f;

	// 1番のアニメーションで動かすブロックの列
	int waveLine_ = 0;

	// 1番のアニメーション用タイマー
	float waveTimer_ = 0.0f;

	// 1番のアニメーションで現在動かしているブロック番号
	//int waveIndex_ = 0;

	// 追加ブロック列を生成
	void InitializeBlockLine1();
	void InitializeBlockLine2();
	void InitializeBlockLine3();

	// 追加ブロック列
	std::vector<WorldTransform*> blockLine1_;
	std::vector<WorldTransform*> blockLine2_;
	std::vector<WorldTransform*> blockLine3_;
};

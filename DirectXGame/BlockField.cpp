#include "BlockField.h"

#include "MyMath.h"

namespace {
constexpr size_t kBlocksPerLine = 10;
constexpr float kBlockSpacing = 2.0f;

void CreateBlockLine(std::vector<KamataEngine::WorldTransform*>& blocks, bool isHorizontal, float fixedCoordinate) {
	for (size_t i = 0; i < kBlocksPerLine; ++i) {
		auto* block = new KamataEngine::WorldTransform();
		block->Initialize();
		block->translation_.x = isHorizontal ? kBlockSpacing * static_cast<float>(i) : fixedCoordinate;
		block->translation_.y = isHorizontal ? fixedCoordinate : kBlockSpacing * static_cast<float>(i);
		block->translation_.z = 0.0f;
		block->matWorld_ = MakeAffineMatrix(block->scale_, block->rotation_, block->translation_);
		block->TransferMatrix();
		blocks.push_back(block);
	}
}

void DeleteBlocks(std::vector<KamataEngine::WorldTransform*>& blocks) {
	for (auto* block : blocks) {
		delete block;
	}
	blocks.clear();
}
} // namespace

void BlockField::Initialize() {
	Release();
	mainLines_.resize(1);
	mainLines_[0].reserve(kBlocksPerLine);
	for (size_t i = 0; i < kBlocksPerLine; ++i) {
		auto* block = new KamataEngine::WorldTransform();
		block->Initialize();
		block->translation_ = {kBlockSpacing * static_cast<float>(i), -2.0f, 0.0f};
		block->matWorld_ = MakeAffineMatrix(block->scale_, block->rotation_, block->translation_);
		block->TransferMatrix();
		mainLines_[0].push_back(block);
	}
	CreateBlockLine(additionalLines_[0], true, 20.0f);
	CreateBlockLine(additionalLines_[1], false, 20.0f);
	CreateBlockLine(additionalLines_[2], false, -2.0f);
}

void BlockField::Release() {
	for (auto& line : mainLines_) {
		DeleteBlocks(line);
	}
	mainLines_.clear();
	for (auto& line : additionalLines_) {
		DeleteBlocks(line);
	}
}

size_t BlockField::MainLineCount() const { return mainLines_.size(); }

size_t BlockField::MainBlockCount(size_t line) const {
	return line < mainLines_.size() ? mainLines_[line].size() : 0;
}

KamataEngine::WorldTransform* BlockField::MainBlockAt(size_t line, size_t index) {
	return line < mainLines_.size() && index < mainLines_[line].size() ? mainLines_[line][index] : nullptr;
}

size_t BlockField::AdditionalBlockCount(size_t line) const {
	return line < additionalLines_.size() ? additionalLines_[line].size() : 0;
}

KamataEngine::WorldTransform* BlockField::AdditionalBlockAt(size_t line, size_t index) {
	return line < additionalLines_.size() && index < additionalLines_[line].size() ? additionalLines_[line][index] : nullptr;
}

size_t BlockField::BlockCount() const {
	size_t count = 0;
	for (const auto& line : mainLines_) count += line.size();
	for (const auto& line : additionalLines_) count += line.size();
	return count;
}

KamataEngine::WorldTransform* BlockField::BlockAt(size_t index) {
	for (auto& line : mainLines_) {
		if (index < line.size()) return line[index];
		index -= line.size();
	}
	for (auto& line : additionalLines_) {
		if (index < line.size()) return line[index];
		index -= line.size();
	}
	return nullptr;
}

#pragma once

#include "KamataEngine.h"

#include <array>
#include <cstddef>
#include <vector>

// ステージ上のブロック配置と、その生成・解放を管理する。
class BlockField {
public:
	BlockField() = default;
	BlockField(const BlockField&) = delete;
	BlockField& operator=(const BlockField&) = delete;

	void Initialize();
	void Release();

	size_t MainLineCount() const;
	size_t MainBlockCount(size_t line) const;
	KamataEngine::WorldTransform* MainBlockAt(size_t line, size_t index);

	size_t AdditionalBlockCount(size_t line) const;
	KamataEngine::WorldTransform* AdditionalBlockAt(size_t line, size_t index);

	size_t BlockCount() const;
	KamataEngine::WorldTransform* BlockAt(size_t index);

private:
	std::vector<std::vector<KamataEngine::WorldTransform*>> mainLines_;
	std::array<std::vector<KamataEngine::WorldTransform*>, 3> additionalLines_;
};

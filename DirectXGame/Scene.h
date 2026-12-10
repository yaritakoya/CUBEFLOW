#pragma once

// シーンの共通インターフェース。呼び出し元は派生クラスを意識せず更新・描画できる。
class Scene {
public:
	enum class Request {
		None,
		StartGame,
		Retry,
		ReturnToTitle,
	};

	virtual ~Scene() = default;
	virtual void Initialize() = 0;
	virtual void Update() = 0;
	virtual void Draw() = 0;
	virtual Request GetRequest() const = 0;
};

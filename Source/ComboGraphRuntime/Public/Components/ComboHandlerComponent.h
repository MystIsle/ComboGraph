// Copyright 2024 Eugen Berencian. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Components/ActorComponent.h"
#include "ComboHandlerComponent.generated.h"

class UComboGraphNode;
class UInputAction;
class UComboGraph;

// Broadcast when a combo node should be launched. The owning project binds this and routes
// the tag to its own action system, keeping this plugin game-agnostic.
DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnPlayComboAction, FGameplayTag, ActionTag);

// 콤보창(다음 타 입력 허용 구간)이 열리는 순간 발화. 게임측 선입력 버퍼의 드레인 훅.
DECLARE_MULTICAST_DELEGATE(FOnComboWindowOpened);
/**
 * Main component to store and handle ComboGraph related data and logic
 */
UCLASS(ClassGroup=("Combo Graph"), Within=Character, meta=(BlueprintSpawnableComponent))
class COMBOGRAPHRUNTIME_API UComboHandlerComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UComboHandlerComponent();

	virtual void BeginPlay() override;

	/**
	 * Entry point to drive the combo with an input. The owning project handles input binding
	 * and calls this (the component no longer binds input itself). Plays the matching opener
	 * when no combo is active, otherwise the next attack in the active sequence.
	 */
	// 반환: 노드 활성화에 성공(발동)했으면 true. 게임측 입력 버퍼가 소비/보존을 판정하는 기준.
	bool ProcessComboAttack(const UInputAction* InputAction);

	/**
	 * Bound by the owning project to actually launch the action for a node's tag (route to its
	 * own action/montage system). Keeps this plugin game-agnostic.
	 */
	UPROPERTY(BlueprintAssignable, Category = "Combo")
	FOnPlayComboAction OnPlayComboAction;

	// 콤보창이 열리는 순간 발화(false→true edge). 게임측 선입력 버퍼가 구독해 드레인한다.
	FOnComboWindowOpened OnComboWindowOpened;

	/** Owning project calls this when the launched combo action finishes, returning the combo to idle. */
	UFUNCTION(BlueprintCallable, Category = "Combo")
	void NotifyComboActionEnded();

	bool GetCanContinueCombo() const { return bCanContinueCombo; }

	void SetCanContinueCombo(bool InCanContinueCombo);

	UComboGraph* GetComboGraph() const { return ComboGraph; }

	bool GetIsComboActive() const { return bIsComboActive; }

protected:
	/**
	 * ComboGraphAsset with defined combo sequences
	 */
	UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "Combo")
	TObjectPtr<UComboGraph> ComboGraph;

private:
	/**
	 * Looking for openers with specific Input Action
	 */
	UComboGraphNode* FindOpenerForInputAction(const UInputAction* InputAction) const;

	/**
	 * Looking for suitable attack in combo sequence for specific Input Action
	 */
	UComboGraphNode* FindNextAttackForCombo(const UComboGraphNode* CurrentComboGraphNode,
	                                        const UInputAction* InputAction) const;

	/** Launches the node's action via OnPlayComboAction (no direct montage playback). */
	void ActivateComboNode(const UComboGraphNode* ComboGraphNode);

	/**
	 * Cached owner character
	 */
	UPROPERTY()
	ACharacter* OwnerCharacter = nullptr;

	/**
	 * Ongoing node in current combo sequence
	 */
	UPROPERTY()
	UComboGraphNode* CurrentComboGraphAttack = nullptr;

	/**
	 * If any combo is active
	 */
	bool bIsComboActive = false;

	/**
	 * Can we continue ongoing combo sequence
	 */
	bool bCanContinueCombo = false;
};

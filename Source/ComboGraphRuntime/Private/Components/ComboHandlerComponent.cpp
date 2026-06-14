// Copyright 2024 Eugen Berencian. All Rights Reserved.


#include "Components/ComboHandlerComponent.h"

#include "ComboGraph.h"
#include "ComboGraphRuntimeLog.h"
#include "InputAction.h"
#include "GameFramework/Character.h"
#include "Nodes/ComboGraphNode.h"
#include "Nodes/ComboGraphOpenerNode.h"

UComboHandlerComponent::UComboHandlerComponent()
{
	PrimaryComponentTick.bCanEverTick = false;
}

void UComboHandlerComponent::BeginPlay()
{
	Super::BeginPlay();

	// Input binding lives in the owning project (the controller drives ProcessComboAttack),
	// so this component only caches its owner here.
	OwnerCharacter = Cast<ACharacter>(GetOwner());
	if (!OwnerCharacter)
	{
		UE_LOG(ComboGraphRuntimeLog, Error, TEXT("[%s - %hs]: can't process combos for non-character owner"),
		       *GetOwner()->GetName(), __FUNCTION__)
	}
}

bool UComboHandlerComponent::ProcessComboAttack(const UInputAction* InputAction)
{
	if (bIsComboActive)
	{
		if (!bCanContinueCombo)
		{
			UE_LOG(ComboGraphRuntimeLog, Display, TEXT("[%s - %hs]: can't continue combo"),
			       *GetOwner()->GetName(), __FUNCTION__)
			return false;
		}

		CurrentComboGraphAttack = FindNextAttackForCombo(CurrentComboGraphAttack, InputAction);
	}
	else
	{
		CurrentComboGraphAttack = FindOpenerForInputAction(InputAction);
	}

	if (!CurrentComboGraphAttack)
	{
		UE_LOG(ComboGraphRuntimeLog, Display, TEXT("[%s - %hs]: could not suitable CurrentComboGraphAttack"),
		       *GetOwner()->GetName(), __FUNCTION__)
		return false;
	}

	ActivateComboNode(CurrentComboGraphAttack);
	return true;
}

UComboGraphNode* UComboHandlerComponent::FindOpenerForInputAction(const UInputAction* InputAction) const
{
	if (!ComboGraph)
	{
		UE_LOG(ComboGraphRuntimeLog, Error, TEXT("[%s - %hs]: have invalid ComboGraph"), *GetOwner()->GetName(),
		       __FUNCTION__)
		return nullptr;
	}

	for (UComboGraphNode* ComboGraphNode : ComboGraph->AllNodes)
	{
		if (ComboGraphNode->IsA<UComboGraphOpenerNode>() && ComboGraphNode->InputAction == InputAction)
		{
			return ComboGraphNode;
		}
	}

	UE_LOG(ComboGraphRuntimeLog, Display, TEXT("[%s - %hs]: can't find opener with %s InputAction"),
	       *GetOwner()->GetName(), __FUNCTION__, *InputAction->GetName())
	return nullptr;
}

UComboGraphNode* UComboHandlerComponent::FindNextAttackForCombo(const UComboGraphNode* CurrentComboGraphNode,
                                                                const UInputAction* InputAction) const
{
	if (!CurrentComboGraphNode)
	{
		UE_LOG(ComboGraphRuntimeLog, Warning, TEXT("[%s - %hs]: get invalid CurrentComboGraphNode"),
		       *GetOwner()->GetName(), __FUNCTION__)
		return nullptr;
	}

	for (UComboGraphNode* ComboGraphNode : CurrentComboGraphNode->ChildrenNodes)
	{
		if (ComboGraphNode->InputAction == InputAction)
		{
			return ComboGraphNode;
		}
	}

	UE_LOG(ComboGraphRuntimeLog, Display, TEXT("[%s - %hs]: can't find next combo sequence attack"),
	       *GetOwner()->GetName(),
	       __FUNCTION__)
	return nullptr;
}

void UComboHandlerComponent::ActivateComboNode(const UComboGraphNode* ComboGraphNode)
{
	if (!ComboGraphNode)
	{
		UE_LOG(ComboGraphRuntimeLog, Warning, TEXT("[%s - %hs]: get invalid ComboGraphNode"), *GetOwner()->GetName(),
		       __FUNCTION__)
		return;
	}

	if (!ComboGraphNode->ActionTag.IsValid())
	{
		UE_LOG(ComboGraphRuntimeLog, Warning, TEXT("[%s - %hs]: ComboGraphNode %s has no valid ActionTag"),
		       *GetOwner()->GetName(), __FUNCTION__, *ComboGraphNode->GetName())
		return;
	}

	bIsComboActive = true;

	// Hand off to the owning project, which routes the tag to its own action system.
	OnPlayComboAction.Broadcast(ComboGraphNode->ActionTag);

	UE_LOG(ComboGraphRuntimeLog, Display, TEXT("[%s - %hs]: activate combo node %s (ActionTag %s)"),
	       *GetOwner()->GetName(), __FUNCTION__, *ComboGraphNode->GetName(), *ComboGraphNode->ActionTag.ToString())
}

void UComboHandlerComponent::NotifyComboActionEnded()
{
	bIsComboActive = false;
	bCanContinueCombo = false;
	CurrentComboGraphAttack = nullptr;
}

void UComboHandlerComponent::SetCanContinueCombo(bool InCanContinueCombo)
{
	if (bCanContinueCombo == InCanContinueCombo)
	{
		return;
	}

	bCanContinueCombo = InCanContinueCombo;

	// 콤보창이 막 열린 순간에만 핑 → 게임측 선입력 버퍼가 조기 입력을 소비.
	if (bCanContinueCombo)
	{
		OnComboWindowOpened.Broadcast();
	}
}

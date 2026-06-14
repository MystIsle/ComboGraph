// Copyright 2024 Eugen Berencian. All Rights Reserved.


#include "Components/ComboHandlerComponent.h"

#include "ComboGraph.h"
#include "ComboGraphRuntimeLog.h"
#include "InputAction.h"
#include "PlayMontageCallbackProxy.h"
#include "GameFramework/Character.h"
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

void UComboHandlerComponent::ProcessComboAttack(const UInputAction* InputAction)
{
	if (bIsComboActive)
	{
		if (!bCanContinueCombo)
		{
			UE_LOG(ComboGraphRuntimeLog, Display, TEXT("[%s - %hs]: can't continue combo"),
			       *GetOwner()->GetName(), __FUNCTION__)
			return;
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
		return;
	}

	PlayComboMontage(CurrentComboGraphAttack);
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

void UComboHandlerComponent::PlayComboMontage(const UComboGraphNode* ComboGraphNode)
{
	if (!ComboGraphNode)
	{
		UE_LOG(ComboGraphRuntimeLog, Warning, TEXT("[%s - %hs]: get invalid ComboGraphNode"), *GetOwner()->GetName(),
		       __FUNCTION__)
		return;
	}

	if (!ComboGraphNode->ComboMontage)
	{
		UE_LOG(ComboGraphRuntimeLog, Warning, TEXT("[%s - %hs]: get ComboGraphNode %s with invalid ComboMontage"),
		       *GetOwner()->GetName(), __FUNCTION__, *ComboGraphNode->GetName())
		return;
	}

	PlayMontageCallbackProxy = UPlayMontageCallbackProxy::CreateProxyObjectForPlayMontage(
		OwnerCharacter->GetMesh(), ComboGraphNode->ComboMontage);
	PlayMontageCallbackProxy->OnBlendOut.AddDynamic(this, &ThisClass::OnMontageBlendOut);
	PlayMontageCallbackProxy->OnInterrupted.AddDynamic(this, &ThisClass::OnMontageInterrupted);
	PlayMontageCallbackProxy->OnCompleted.AddDynamic(this, &ThisClass::OnMontageCompleted);

	bIsComboActive |= true;

	UE_LOG(ComboGraphRuntimeLog, Display, TEXT("[%s - %hs]: play combo montage %s"), *GetOwner()->GetName(),
	       __FUNCTION__, *ComboGraphNode->ComboMontage->GetName())
}

void UComboHandlerComponent::OnMontageBlendOut(FName NotifyName)
{
	UE_LOG(ComboGraphRuntimeLog, Display, TEXT("[%s - %hs]: combo sequence get montage blend out"),
	       *GetOwner()->GetName(), __FUNCTION__)
}

void UComboHandlerComponent::OnMontageInterrupted(FName NotifyName)
{
	UE_LOG(ComboGraphRuntimeLog, Display, TEXT("[%s - %hs]: combo sequence get montage interrupted"),
	       *GetOwner()->GetName(), __FUNCTION__)

	bIsComboActive = false;
}

void UComboHandlerComponent::OnMontageCompleted(FName NotifyName)
{
	UE_LOG(ComboGraphRuntimeLog, Display, TEXT("[%s - %hs]: combo sequence get montage completed"),
	       *GetOwner()->GetName(), __FUNCTION__)

	bIsComboActive = false;
}

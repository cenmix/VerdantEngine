#pragma once

#include <vector>
#include <memory>
#include <string>
#include "scene.h"

class Action
{
public:
    virtual ~Action() = default;
    virtual void Undo() = 0;
    virtual void Redo() = 0;
    virtual std::string GetName() const = 0;
};

class UndoSystem
{
public:
    static const int MAX_HISTORY = 100;
    
    void ExecuteAction(std::unique_ptr<Action> action);
    void Undo();
    void Redo();
    bool CanUndo() const;
    bool CanRedo() const;
    std::string GetUndoName() const;
    std::string GetRedoName() const;
    void Clear();
    
private:
    std::vector<std::unique_ptr<Action>> m_UndoStack;
    std::vector<std::unique_ptr<Action>> m_RedoStack;
};

class AddObjectAction : public Action
{
public:
    AddObjectAction(SceneData* sceneData, const SceneObject& obj, int index);
    void Undo() override;
    void Redo() override;
    std::string GetName() const override { return "Add Object"; }
    
private:
    SceneData* m_SceneData;
    SceneObject m_Object;
    int m_Index;
};

class RemoveObjectAction : public Action
{
public:
    RemoveObjectAction(SceneData* sceneData, const SceneObject& obj, int index);
    void Undo() override;
    void Redo() override;
    std::string GetName() const override { return "Remove Object"; }
    
private:
    SceneData* m_SceneData;
    SceneObject m_Object;
    int m_Index;
};

class ModifyObjectAction : public Action
{
public:
    ModifyObjectAction(SceneData* sceneData, int index, 
                       const SceneObject& oldState, const SceneObject& newState);
    void Undo() override;
    void Redo() override;
    std::string GetName() const override { return "Modify Object"; }
    
private:
    SceneData* m_SceneData;
    int m_Index;
    SceneObject m_OldState;
    SceneObject m_NewState;
};

class TransformAction : public Action
{
public:
    TransformAction(SceneData* sceneData, int index,
                    const float oldPos[3], const float oldRot[3], const float oldScale[3],
                    const float newPos[3], const float newRot[3], const float newScale[3]);
    void Undo() override;
    void Redo() override;
    std::string GetName() const override { return "Transform"; }
    
private:
    SceneData* m_SceneData;
    int m_Index;
    float m_OldPos[3], m_OldRot[3], m_OldScale[3];
    float m_NewPos[3], m_NewRot[3], m_NewScale[3];
};

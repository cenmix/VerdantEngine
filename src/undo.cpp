#include "undo.h"

void UndoSystem::ExecuteAction(std::unique_ptr<Action> action)
{
    action->Redo();
    
    m_UndoStack.push_back(std::move(action));
    
    m_RedoStack.clear();
    
    while (m_UndoStack.size() > MAX_HISTORY)
    {
        m_UndoStack.erase(m_UndoStack.begin());
    }
}

void UndoSystem::Undo()
{
    if (!CanUndo()) return;
    
    auto action = std::move(m_UndoStack.back());
    m_UndoStack.pop_back();
    
    action->Undo();
    
    m_RedoStack.push_back(std::move(action));
}

void UndoSystem::Redo()
{
    if (!CanRedo()) return;
    
    auto action = std::move(m_RedoStack.back());
    m_RedoStack.pop_back();
    
    action->Redo();
    
    m_UndoStack.push_back(std::move(action));
}

bool UndoSystem::CanUndo() const
{
    return !m_UndoStack.empty();
}

bool UndoSystem::CanRedo() const
{
    return !m_RedoStack.empty();
}

std::string UndoSystem::GetUndoName() const
{
    if (!CanUndo()) return "";
    return m_UndoStack.back()->GetName();
}

std::string UndoSystem::GetRedoName() const
{
    if (!CanRedo()) return "";
    return m_RedoStack.back()->GetName();
}

void UndoSystem::Clear()
{
    m_UndoStack.clear();
    m_RedoStack.clear();
}

AddObjectAction::AddObjectAction(SceneData* sceneData, const SceneObject& obj, int index)
    : m_SceneData(sceneData), m_Object(obj), m_Index(index)
{
}

void AddObjectAction::Undo()
{
    if (m_Index >= 0 && m_Index < (int)m_SceneData->objects.size())
    {
        m_SceneData->objects.erase(m_SceneData->objects.begin() + m_Index);
    }
}

void AddObjectAction::Redo()
{
    if (m_Index >= 0 && m_Index <= (int)m_SceneData->objects.size())
    {
        m_SceneData->objects.insert(m_SceneData->objects.begin() + m_Index, m_Object);
    }
}

RemoveObjectAction::RemoveObjectAction(SceneData* sceneData, const SceneObject& obj, int index)
    : m_SceneData(sceneData), m_Object(obj), m_Index(index)
{
}

void RemoveObjectAction::Undo()
{
    if (m_Index >= 0 && m_Index <= (int)m_SceneData->objects.size())
    {
        m_SceneData->objects.insert(m_SceneData->objects.begin() + m_Index, m_Object);
    }
}

void RemoveObjectAction::Redo()
{
    if (m_Index >= 0 && m_Index < (int)m_SceneData->objects.size())
    {
        m_SceneData->objects.erase(m_SceneData->objects.begin() + m_Index);
    }
}

ModifyObjectAction::ModifyObjectAction(SceneData* sceneData, int index,
                                       const SceneObject& oldState, const SceneObject& newState)
    : m_SceneData(sceneData), m_Index(index), m_OldState(oldState), m_NewState(newState)
{
}

void ModifyObjectAction::Undo()
{
    if (m_Index >= 0 && m_Index < (int)m_SceneData->objects.size())
    {
        m_SceneData->objects[m_Index] = m_OldState;
    }
}

void ModifyObjectAction::Redo()
{
    if (m_Index >= 0 && m_Index < (int)m_SceneData->objects.size())
    {
        m_SceneData->objects[m_Index] = m_NewState;
    }
}

TransformAction::TransformAction(SceneData* sceneData, int index,
                                 const float oldPos[3], const float oldRot[3], const float oldScale[3],
                                 const float newPos[3], const float newRot[3], const float newScale[3])
    : m_SceneData(sceneData), m_Index(index)
{
    for (int i = 0; i < 3; i++)
    {
        m_OldPos[i] = oldPos[i];
        m_OldRot[i] = oldRot[i];
        m_OldScale[i] = oldScale[i];
        m_NewPos[i] = newPos[i];
        m_NewRot[i] = newRot[i];
        m_NewScale[i] = newScale[i];
    }
}

void TransformAction::Undo()
{
    if (m_Index >= 0 && m_Index < (int)m_SceneData->objects.size())
    {
        for (int i = 0; i < 3; i++)
        {
            m_SceneData->objects[m_Index].transform.position[i] = m_OldPos[i];
            m_SceneData->objects[m_Index].transform.rotation[i] = m_OldRot[i];
            m_SceneData->objects[m_Index].transform.scale[i] = m_OldScale[i];
        }
    }
}

void TransformAction::Redo()
{
    if (m_Index >= 0 && m_Index < (int)m_SceneData->objects.size())
    {
        for (int i = 0; i < 3; i++)
        {
            m_SceneData->objects[m_Index].transform.position[i] = m_NewPos[i];
            m_SceneData->objects[m_Index].transform.rotation[i] = m_NewRot[i];
            m_SceneData->objects[m_Index].transform.scale[i] = m_NewScale[i];
        }
    }
}

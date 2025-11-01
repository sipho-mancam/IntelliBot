#include "ProjectManager.h"

ProjectManager::ProjectManager()
{
	contextManager = std::make_unique<ContextManager>();
}

bool ProjectManager::startProject(const std::string& projectName)
{
	if(activeProjects.contains(projectName) && activeProjects[projectName])
	{
		return false; // Project already active
	}

	if(!activeProjects.contains(projectName))
	{
		activeProjects[projectName] = true;
	}
	else
	{
		activeProjects[projectName] = true;
	}
	return true; // New project started
}

void ProjectManager::clearProject(const std::string& projectName)
{
	if(activeProjects.contains(projectName))
	{
		activeProjects[projectName] = false;
	}
}

json ProjectManager::getContext(json& message)
{
	return message;
}

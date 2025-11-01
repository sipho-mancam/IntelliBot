#pragma once
#include <unordered_map>
#include <string>
#include <nlohmann/json.hpp>
#include "ContextManager.h"

using json = nlohmann::json;

class ProjectManager
{
public:
	ProjectManager();
	~ProjectManager() = default;

	bool startProject(const std::string& projectName);
	void clearProject(const std::string& projectName);
	json getContext(json& message);

private:
	std::unordered_map<std::string, bool> activeProjects;
	std::unique_ptr<ContextManager> contextManager;
};


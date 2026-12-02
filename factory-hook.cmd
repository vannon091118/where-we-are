@echo off
set "FACTORY_HOOK_SELBST=%~f0"
node "%~dp0.agents_factory\ci\hook-dispatch.mjs" %*

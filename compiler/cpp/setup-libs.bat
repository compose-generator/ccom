@echo off
mkdir lib
cd lib
mkdir json
curl -SsL "https://github.com/nlohmann/json/releases/download/v3.12.0/json.hpp" --output lib/json/json.hpp
git clone --depth 1 --branch v1.18.0 https://github.com/google/googletest.git
// Small JSON reader with no engine dependency, so the game and the tests load data the same way.
#pragma once

#include <string>
#include <utility>
#include <vector>

namespace vb
{
class Json
{
public:
	enum class Kind { Null, Bool, Number, String, Array, Object };

	// Returns false and fills Error if Text is not valid JSON.
	static bool Parse(const std::string& Text, Json& Out, std::string& Error);

	// Missing keys and out-of-range indices return a shared Null value.
	const Json& operator[](const char* Key) const;
	const Json& At(size_t Index) const;

	Kind GetKind() const { return Type; }
	bool IsNull() const { return Type == Kind::Null; }
	size_t Size() const { return Items.size(); }
	const std::vector<Json>& Elements() const { return Items; }

	float Num(float Default = 0.f) const { return Type == Kind::Number ? static_cast<float>(Number) : Default; }
	int Int(int Default = 0) const { return Type == Kind::Number ? static_cast<int>(Number) : Default; }
	bool Flag() const { return Number != 0.0; } // True for true and for any number but 0.
	const std::string& Str() const { return Text; }

private:
	friend class JsonParser;

	Kind Type = Kind::Null;
	double Number = 0.0;
	std::string Text;
	std::vector<Json> Items;
	std::vector<std::pair<std::string, Json>> Fields;
};
}

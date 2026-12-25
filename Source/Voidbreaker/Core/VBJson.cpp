#include "VBJson.h"

#include <cstdlib>

namespace vb
{
class JsonParser
{
public:
	explicit JsonParser(const std::string& InText) : Text(InText) {}

	bool Run(Json& Out, std::string& Error)
	{
		// Skip a UTF-8 byte order mark if an editor added one.
		if (Text.compare(0, 3, "\xEF\xBB\xBF") == 0)
		{
			Pos = 3;
		}
		if (Value(Out, 0))
		{
			Space();
			if (Pos == Text.size())
			{
				return true;
			}
		}
		Error = "invalid JSON near character " + std::to_string(Pos);
		return false;
	}

private:
	static constexpr int MaxDepth = 32;

	const std::string& Text;
	size_t Pos = 0;

	char Peek() const { return Pos < Text.size() ? Text[Pos] : '\0'; }

	void Space()
	{
		while (Pos < Text.size() && (Text[Pos] == ' ' || Text[Pos] == '\n' || Text[Pos] == '\r' || Text[Pos] == '\t'))
		{
			++Pos;
		}
	}

	bool Eat(char C)
	{
		Space();
		if (Peek() != C)
		{
			return false;
		}
		++Pos;
		return true;
	}

	bool Word(const char* Expected)
	{
		const std::string Want(Expected);
		if (Text.compare(Pos, Want.size(), Want) != 0)
		{
			return false;
		}
		Pos += Want.size();
		return true;
	}

	bool Value(Json& Out, int Depth)
	{
		if (Depth > MaxDepth)
		{
			return false;
		}
		Space();
		switch (Peek())
		{
		case '{':
			return Object(Out, Depth);
		case '[':
			return Array(Out, Depth);
		case '"':
			Out.Type = Json::Kind::String;
			return String(Out.Text);
		case 't':
			Out.Type = Json::Kind::Bool;
			Out.Number = 1.0;
			return Word("true");
		case 'f':
			Out.Type = Json::Kind::Bool;
			return Word("false");
		case 'n':
			return Word("null");
		default:
			return Number(Out);
		}
	}

	bool Number(Json& Out)
	{
		const char* Start = Text.c_str() + Pos;
		char* End = nullptr;
		Out.Number = std::strtod(Start, &End);
		if (End == Start)
		{
			return false;
		}
		Out.Type = Json::Kind::Number;
		Pos += static_cast<size_t>(End - Start);
		return true;
	}

	bool Array(Json& Out, int Depth)
	{
		Out.Type = Json::Kind::Array;
		++Pos;
		if (Eat(']'))
		{
			return true;
		}
		do
		{
			Out.Items.emplace_back();
			if (!Value(Out.Items.back(), Depth + 1))
			{
				return false;
			}
		} while (Eat(','));
		return Eat(']');
	}

	bool Object(Json& Out, int Depth)
	{
		Out.Type = Json::Kind::Object;
		++Pos;
		if (Eat('}'))
		{
			return true;
		}
		do
		{
			Space();
			std::string Key;
			if (!String(Key) || !Eat(':'))
			{
				return false;
			}
			Out.Fields.emplace_back(std::move(Key), Json());
			if (!Value(Out.Fields.back().second, Depth + 1))
			{
				return false;
			}
		} while (Eat(','));
		return Eat('}');
	}

	bool String(std::string& Out)
	{
		if (Peek() != '"')
		{
			return false;
		}
		++Pos;
		while (Pos < Text.size())
		{
			const char C = Text[Pos++];
			if (C == '"')
			{
				return true;
			}
			if (C != '\\')
			{
				Out += C;
				continue;
			}
			const char Escape = Peek();
			++Pos;
			switch (Escape)
			{
			case 'n': Out += '\n'; break;
			case 't': Out += '\t'; break;
			case 'r': Out += '\r'; break;
			case '"':
			case '\\':
			case '/': Out += Escape; break;
			default: return false; // Data files are UTF-8, so \u escapes are not needed.
			}
		}
		return false;
	}
};

static const Json NullValue;

bool Json::Parse(const std::string& Text, Json& Out, std::string& Error)
{
	Out = Json();
	return JsonParser(Text).Run(Out, Error);
}

const Json& Json::operator[](const char* Key) const
{
	for (const auto& Field : Fields)
	{
		if (Field.first == Key)
		{
			return Field.second;
		}
	}
	return NullValue;
}

const Json& Json::At(size_t Index) const
{
	return Index < Items.size() ? Items[Index] : NullValue;
}
}

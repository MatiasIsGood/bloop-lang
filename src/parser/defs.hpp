#pragma once

#include <vector>
#include <memory>
#include <cstddef>
#include <iterator>

namespace bloop {
	class CPunctuationToken;
	class CToken;
}
namespace bloop::ast {
	struct Statement;
	struct Expression;
}

namespace bloop::parser {

	using UniqueStatement = std::unique_ptr<bloop::ast::Statement>;
	using UniqueExpression = std::unique_ptr<bloop::ast::Expression>;

	struct IStatement {
		virtual ~IStatement() = default;
	protected:
		[[nodiscard]] virtual UniqueStatement ToStatement() = 0;
	};

	using ParserIterator = std::vector<bloop::CToken*>::iterator;

	class CParser {
	public:
		CParser() = delete;
		explicit CParser(ParserIterator& pos, ParserIterator& end) : m_iterPos(pos), m_iterEnd(end) {}
		virtual ~CParser() = default;

		[[nodiscard]] constexpr bool IsEndOfBuffer() const noexcept { return m_iterPos == m_iterEnd; }
		[[nodiscard]] constexpr auto GetIteratorSafe() { return IsEndOfBuffer() ? *std::prev(m_iterPos) : *m_iterPos; }
		[[nodiscard]] constexpr auto GetIteratorSafe() const { return IsEndOfBuffer() ? *std::prev(m_iterPos) : *m_iterPos; }

		constexpr void Advance(std::ptrdiff_t amount) const noexcept { std::advance(m_iterPos, amount); }
		[[nodiscard]] constexpr bool CanPeek(std::ptrdiff_t amount) const noexcept { return amount >= 0 && std::distance(m_iterPos, m_iterEnd) > amount; }
		[[nodiscard]] constexpr auto Peek(std::ptrdiff_t amount) const noexcept { return std::next(m_iterPos, amount); }

	protected:
		ParserIterator& m_iterPos;
		ParserIterator& m_iterEnd;
	};

	// how deeply code may nest: brackets, calls, prefix/postfix and binary operator chains, blocks.
	// every stage after the parser (resolver, bytecode emitter, the tree's destructors) recurses over
	// the syntax tree, so without a cap a script like "((((...1))))" overflows the native stack.
	// at this limit the worst cases (nested parentheses, lambdas, literals) compile on a 512 KB thread stack
	inline constexpr std::size_t MAX_NESTING_DEPTH = 256;

	// counts nesting into CParserContext::m_uDepth for as long as it lives
	class CNestingGuard {
	public:
		explicit CNestingGuard(std::size_t& depth) noexcept : m_rDepth(depth) {}
		~CNestingGuard() { m_rDepth -= m_uAdded; }
		CNestingGuard(const CNestingGuard&) = delete;
		CNestingGuard& operator=(const CNestingGuard&) = delete;

		// throws a ParserError (at the parser's current token) when the code nests too deeply
		void Add(std::size_t amount, const CParser& at);

	private:
		std::size_t& m_rDepth;
		std::size_t m_uAdded{};
	};

	template<class Type>
	class CParserSingle : public CParser
	{
	public:
		CParserSingle() = delete;
		explicit CParserSingle(ParserIterator& pos, ParserIterator& end) : CParser(pos, end) {}
		CParserSingle operator=(const CParserSingle&) = delete;

	protected:
		const Type* m_pToken{};
	};
}

#include <algorithm>
#include <boost/multiprecision/cpp_bin_float.hpp>
#include <boost/multiprecision/fwd.hpp>
#include <climits>
#include <variant>
#ifdef LESSET
    #error "Only include lesset.hpp once."
#endif

#define LESSET

#include <complex>
#include <limits>
#include <cctype>
#include <random>
#include <iostream>
#include <string>
#include <utility>
#include <vector>
#include <boost/math/constants/constants.hpp>
#include <sstream>
#include <boost/multiprecision/cpp_complex.hpp>
#include <boost/math/ccmath/fmod.hpp>
#include <type_traits>
#include <unordered_map>
#include <future>
#include <boost/math/special_functions.hpp>
#include <map>
#include <boost/unordered/concurrent_flat_map.hpp>

struct Instance;

namespace lessetB
{
    struct CustomSymbols;
}

using graphNumType = double;
using graphNum = std::complex<graphNumType>;

inline bool containsX(const std::string &input, lessetB::CustomSymbols &customSymbols);
namespace lessetB
{

bool isValidInput(char);
inline graphNum sscanfWrapper(const std::string &s)
{
    int successfullyConverted{};
    graphNumType re{},im{};
    // Truncate if too many digits
    if(s.length()>32)
    {
        std::string reStr=s.substr(1,s.find(',')-1);
        std::string imStr=s.substr(s.find(',')+1);
        if(imStr[imStr.length()-1]==')') imStr.pop_back();
        reStr=reStr.substr(0,14);
        imStr=imStr.substr(0,14);
        std::string combined = reStr+','+imStr;
        successfullyConverted=sscanf(combined.c_str(),"%lf,%lf", &re,&im);
    }
    else if(s.contains(',')) successfullyConverted = sscanf(s.c_str(),"(%lf,%lf", &re,&im);
    else successfullyConverted = sscanf(s.c_str(),"%lf", &re)+1;
    assert(successfullyConverted==2);
    return {re,im};

}

inline graphNum sscanfWrapper(const std::string &s, int &converted)
{
    graphNumType re{},im{};
    converted=sscanf(s.c_str(),"(%lf,%lf", &re,&im);
    return {re,im};

}

using namespace boost::multiprecision;


constexpr int maxPrecision = 100;     // Really powerful, upper limit for precision in calculations. Must be >=16 I think. Constants have up to 100 decimal places.
constexpr int defaultPrecision = 20;  // What is shown by default. Should not be higher than max.

static_assert(maxPrecision>=defaultPrecision, "Default precision should not exceed maximum");

#define MAX_KEYWORD_LENGTH 33 // Also limits custom keywords

enum pass : char8_t
{
    INITIAL,
    INVALID,

    SUBEXPRESSIONS,
    CS1,
    FUNCTIONS,
    CS2,
    UNARY_OPS,
    CS3,
    EXPONENTIATION,
    CS4,
    UNARY_MINUS,
    CS5,
    NOT,
    CS6,
    MULTIPLICATION_IMPLICIT,
    MULTIPLICATION,
    CS7,
    ADDITION,
    CS8,
    BITWISE0,
    CS9,
    SPACESHIP,
    CS10,
    COMPARISONS1,
    CS11,
    COMPARISONS2,
    CS12,
    BITWISE1,
    CS13,
    BITWISE2,
    CS14,
    BITWISE3,
    CS15,
    LOGIC1,
    CS16,
    LOGIC2,
    CS17,
    LOGIC3,
    CS18,
};

enum operatorAttributes : char8_t
{
    NOP=0,
    BINARY=1<<0,
    U_PREFIX=1<<1,
    U_POSTFIX=1<<2,
    L_ASSOCIATIVE=1<<3,
    R_ASSOCIATIVE=1<<4,
    FUNCTION_LIKE=U_PREFIX|R_ASSOCIATIVE,
};

inline operatorAttributes operator & (operatorAttributes lhs, operatorAttributes rhs) {return static_cast<operatorAttributes>(std::to_underlying(lhs)&std::to_underlying(rhs));}
inline operatorAttributes operator | (operatorAttributes lhs, operatorAttributes rhs) {return static_cast<operatorAttributes>(std::to_underlying(lhs)|std::to_underlying(rhs));}
inline operatorAttributes operator + (operatorAttributes lhs, operatorAttributes rhs) {return static_cast<operatorAttributes>(std::to_underlying(lhs)+std::to_underlying(rhs));}
enum class tokenType : char8_t
{
    BINARYOP,
    UNARYOP,
    VARIABLE,
    CONSTANT,
    FUNCTION, // Simple baby functions

    SUBEXPR,
    // Multiarg functions
    IF,
    NUMBER,
    ROOT,
    LOG,
    DIFF,
    MEAN,
    MEDIAN,
    STDEVP,
    GCF,
    LCM,
    RNDINT,
    ROUND,
    TRUNC,
    RNDSEL,
    ABS,
    MAX,
    SMAX,
    SMIN,
    SABS,
    MIX,
    MIN,
    ATAN2,
    ATAN2_SQUARED,
    FROM_HEX,
    FROM_BIN,
    FROM_OCT,
    IN_RANGE,

    CUSTOMFN,
    CUSTOMOP,
    LERP,
    SPLINE,

    LIST,
    LIST_INDEX,
    LIST_SIZE,

    // These return lists
    LIST_FN,
    REPEAT,
    SORT,
    SHUFFLE,
    UNIQUE,
    FOREACH,

    VECTOR,
    VEC_FN,


    INVALID, // Placeholder
};

enum class tokenCategory : char8_t
{
    NUMBER,
    LIST,
    FUNCTION,
    SUBEXPR,
    OPERATOR,
    INVALID,
};

enum class optionFlags : char8_t
{
    GRAPH = 1<<0,
    GRAPH3D = 1<<1,
    PRETTY_FRACTIONS = 1<<2,
    PRETTY_OTHER = 1<<3,


};

bool isNumberPart(char input);

inline bool isRealNumber(const std::string &input, bool disallowSpecials=false);

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

struct Frac
{
    float numer{};
    float denom{};
    // Frac(float inX, float inY) : numer(inX), denom(inY){}
};

struct Options
{
    bool graph{};
    cpp_complex<maxPrecision> xMin;
    cpp_complex<maxPrecision> xMax;
    cpp_complex<maxPrecision> xStep; // Hey, reference
    cpp_complex<maxPrecision> aroundTruthinessLeniency{0.01};
    bool interpolateDiscontinuities{};
    bool prioritizeImplicitMultiplication{true};
    // Used to prevent defining a recursive function from the graphing menu.
    // This is still possible in scripts (and you can trap the calculator in a loop until you hit the recursion limit)
    std::string definesFunction;
    bool prettyPrinting{true};
    std::string ans;
    bool graph3D{};
    bool fractions{};

};



struct Function
{
    bool operator ==(const Function &other) const
    {
        return this->definition==other.definition && this->argNames==other.argNames && this->argc == other.argc;
    }

    bool operator !=(const Function &other) const
    {
        return !(this->definition==other.definition && this->argNames==other.argNames && this->argc == other.argc);
    }
    std::string definition;
    std::vector<std::string> argNames;
    size_t argc{1};
};

struct Operation
{
    std::string m_def;
    pass m_precedence{};
    operatorAttributes m_info{};

    std::array<std::string, 2> m_argNames{};

    bool operator ==(const Operation &other)
    {
        return m_precedence==other.m_precedence && m_info==other.m_info && m_argNames==other.m_argNames;
    }
};

struct List
{
    std::vector<std::string> m_values;
    tokenType m_type=tokenType::LIST;

    template<typename T> [[nodiscard]] T get(const size_t i) const
    {
        if constexpr(std::is_same<T,cpp_complex<maxPrecision>>()) return static_cast<cpp_complex<maxPrecision>>(m_values[i]);
        else return sscanfWrapper(m_values[i]);
    }
    [[nodiscard]] tokenType type() const {return m_type;}
    explicit List(const std::vector<std::string> &values) : m_values(values){};
    List() = default;
};

struct CustomSymbols
{
    std::unordered_map<std::string, std::string> m_variables;
    std::unordered_map<std::string, lessetB::Function> m_functions;
    std::unordered_map<std::string, lessetB::Operation> m_operations;
    std::unordered_map<std::string, lessetB::List> m_lists;
};




class Token;


////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "globals.hpp"


[[nodiscard]] inline std::string cleanInput(const std::string& s, bool changeSeparators = true, bool deleteComments=true)
{
    std::string equation=s;
    if(deleteComments && equation.contains('#')) equation.erase(equation.find('#'));
    for(size_t i{}; i < equation.length(); i++)
        if(equation.at(i) < ' ') equation.erase(i--, 1); // Delete unprintable characters and unicode
    for(size_t i{}; i < equation.length(); i++)
    {
        if(changeSeparators)
        {
            if(globals::useDecimalComma && equation.at(i) == ',') equation.at(i) = '.';
            if(globals::useDecimalComma && equation.at(i) == ';') equation.at(i) = ',';
        }
        if(!(isValidInput(equation.at(i)))) equation.erase(equation.begin() + i--); // Basic garbage removal
    }
    return equation;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
class Token
{

    private:

    std::string m_value{};
    graphNum m_num{NAN,NAN};
    tokenType m_type{tokenType::INVALID};
    operatorAttributes m_info{NOP};
    tokenCategory m_category{tokenCategory::INVALID};
    pass m_precedence{INITIAL};



    ///////////////////////////////////////////////
    [[nodiscard]] tokenType determineType(std::string &value)
    {

        if(isRealNumber(value)) return tokenType::NUMBER;

        for(size_t i{MAX_KEYWORD_LENGTH}; i>0; i--)
        {
            if(i>value.length())
            {
                i=value.length();
                if(i==0) return tokenType::INVALID;
            }

            if(globals::userFunctions.contains(value.substr(0,i)))
            {
                return tokenType::CUSTOMFN;
            }
        }

        for(size_t i{MAX_KEYWORD_LENGTH}; i>0; i--)
        {
            if(i>value.length())
            {
                i=value.length();
                if(i==0) return tokenType::INVALID;
            }
            if(globals::userOperations.contains(value.substr(0,i)))
            {
                return tokenType::CUSTOMOP;
            }
        }

        if(!value.empty() && value.at(0)=='(')
        {
            std::stringstream ss;
            ss<<value;
            bool isComplexNum{true};
            std::complex<float> num(NAN,NAN);
            ss<<')';
            ss>>num;

            if(num.real()!=num.real() && num.imag()!=num.imag())
            {
                isComplexNum=false;
            }
            if(isComplexNum) return tokenType::CONSTANT;
        }

        if((globals::userVariables.contains(value)) || globals::constants.contains(value)) return tokenType::CONSTANT;

        if(value=="h*") return tokenType::BINARYOP;

        else if(isSubexpr(value)) return tokenType::SUBEXPR;
        else if(isAbs(value)) return tokenType::ABS;
        tokenType m_typeCandidate=isMultiArgFunction(value);

        if(m_typeCandidate==tokenType::INVALID)
        {
            std::string candidate;
            for(size_t i{MAX_KEYWORD_LENGTH}; i>0; i--)
            {
                if(i>value.length())
                {
                    i=value.length();
                    if(i==0) return tokenType::INVALID;
                }
                candidate=value.substr(0,i);
                if(globals::symbols.contains(candidate))
                {
                    return globals::symbols.find(candidate)->second;
                }
            }
        }
        return m_typeCandidate;
    }

    ///////////////////////////////////////////////
    tokenType isMultiArgFunction(const std::string &input)
    {
        size_t offset{};
        tokenType type{tokenType::INVALID};

        for(size_t i{MAX_KEYWORD_LENGTH}; i>0; i--)
        {
            if(globals::multiArgFunctions.contains(input.substr(0,i)))
            {
                type=globals::multiArgFunctions.find(input.substr(0,i))->second;
                offset=globals::multiArgFunctions.find(input.substr(0,i))->first.length()+1;
                break;
            }
        }
        if(type==tokenType::INVALID) return type;
        for(size_t i{offset}; i<input.length(); i++)
        {
            m_value.push_back(input.at(i));
        }
        if(offset>=input.length()) return tokenType::INVALID;
        return type;
    }
    ///////////////////////////////////////////////
    bool isAbs(const std::string &input)
    {
        if((input.at(0)!='|') && !input.starts_with("abs(")) return false;

        if(input.at(0)=='|') for(size_t i{1}; i<input.length()-1; i++) m_value.push_back(input.at(i));
        else for(size_t i{4}; i<input.length(); i++) m_value.push_back(input.at(i));
        if(input.at(input.length()-1)!='|') m_value.push_back(input.at(input.length()-1));
        for(size_t i{}; i<input.length(); i++)
        {
            if(input.at(i)!='|') return true;
        }
        return false;
    }
    ///////////////////////////////////////////////
    [[nodiscard]] static bool isSubexpr(std::string &input)
    {
        if(input.contains(')') && input.length()<2) return false;
        if(input.at(0)=='(')
        {
            input.erase(0, 1);
            return true;
        }
        return false;
    }
    ///////////////////////////////////////////////
    [[nodiscard]] static std::string replaceConstants(const std::string &input)
    {

        if(globals::constants.contains(input)) return globals::constants.find(input)->second;
        if(globals::userVariables.contains(input)) return globals::userVariables.find(input)->second;

        return input;
    }
    ///////////////////////////////////////////////
    [[nodiscard]]operatorAttributes determineOperatorAttributes() const
    {
        if(m_category==tokenCategory::OPERATOR)
        {
            switch(m_type)
            {
                case tokenType::BINARYOP:
                {
                    if(m_value=="^" || m_value=="**") return BINARY+R_ASSOCIATIVE;
                    return BINARY+L_ASSOCIATIVE;
                }
                case tokenType::UNARYOP:
                {
                    if(m_value=="-" || m_value=="NOT" || m_value=="B!" || m_value=="~") return U_PREFIX+L_ASSOCIATIVE;

                    else return U_POSTFIX+L_ASSOCIATIVE;
                }
                default: return NOP;
            }
        }
        else if(m_category==tokenCategory::FUNCTION)
        {
            return FUNCTION_LIKE;
        }
        else return NOP;
    }
    ///////////////////////////////////////////////
    [[nodiscard]] static tokenCategory determineTokenCategory(tokenType type)
    {
        if(type==tokenType::NUMBER || type==tokenType::VARIABLE || type==tokenType::CONSTANT) return tokenCategory::NUMBER;

        if(type==tokenType::LIST || type == tokenType::VECTOR)                                                     return tokenCategory::LIST;

        if(type==tokenType::FUNCTION)                                                                              return tokenCategory::FUNCTION;

        if(type==tokenType::BINARYOP || type==tokenType::UNARYOP || type==tokenType::CUSTOMOP)                     return tokenCategory::OPERATOR;

        if(type==tokenType::INVALID)                                                                               return tokenCategory::INVALID;

        return tokenCategory::SUBEXPR;
    }
    ///////////////////////////////////////////////
    ///////////////////////////////////////////////

    public:

    Token()
    = default;

    ///////////////////////////////////////////////
    [[nodiscard]] pass precedence() const
    {
        if(m_precedence!=INITIAL) return m_precedence;
        if(m_category==tokenCategory::OPERATOR)
        {
            if(!globals::options.prioritizeImplicitMultiplication && m_value=="h*") return MULTIPLICATION;
            return globals::opToPriority.at(m_value);
        }
        switch(m_category)
        {
            case tokenCategory::SUBEXPR: return SUBEXPRESSIONS;
            case tokenCategory::FUNCTION: return FUNCTIONS;
            default: return INVALID;
        }
    }

    [[nodiscard]] operatorAttributes opAttribs() const
    {
        return m_info;
    }

    explicit Token(std::string value)
    {
        if(globals::options.graph) // The things you do to make graphing faster...
        {
            if(value=="(0,1")
            {
                m_num=graphNum(0,1);
                m_type=tokenType::CONSTANT;
                m_category=tokenCategory::NUMBER;
                m_precedence=INVALID;
                m_info=operatorAttributes::NOP;
                return;
            }
            tokenType potentialNumberType{tokenType::INVALID};
            if(isRealNumber(value,true))
            {

                m_type=tokenType::NUMBER;
                m_category=tokenCategory::NUMBER;
                m_precedence=INVALID;
                m_info=operatorAttributes::NOP;

                m_num=sscanfWrapper("("+m_value+",0");
                return;
            }
            int successfullyConverted{};
            m_num=sscanfWrapper(value, successfullyConverted);
            if(successfullyConverted==2)
            {
                m_type=tokenType::CONSTANT;
                m_category=tokenCategory::NUMBER;
                m_precedence=INVALID;
                m_info=operatorAttributes::NOP;
                return;
            }

            if(globals::userVariables.contains(value) || globals::constants.contains(value))
            {
                potentialNumberType=tokenType::CONSTANT;
                m_value=replaceConstants(value);
                if(m_value=="rnd" || m_value=="rndint") potentialNumberType=tokenType::INVALID;
            }
            if(potentialNumberType!=tokenType::INVALID && potentialNumberType!=tokenType::CONSTANT)
            {
                if(value.contains(',')) m_num=sscanfWrapper(value);
                else if(!value.contains('(')) m_num=sscanfWrapper("("+value+",0");
                else
                {
                    m_num=sscanfWrapper(value);
                }

                if(m_num==m_num || m_value=="nan")
                {
                    m_type=potentialNumberType;
                    m_category=tokenCategory::NUMBER;
                    return;
                }

            }
            else if(potentialNumberType==tokenType::CONSTANT)
            {
                if(m_value.contains(',')) m_num=sscanfWrapper(m_value);
                else m_num=sscanfWrapper("("+m_value+",0");
                m_type=tokenType::CONSTANT;
                m_category=tokenCategory::NUMBER;
                return;
            }
        }

        m_type=determineType(value);
        if(m_type==tokenType::CONSTANT) m_value=replaceConstants(value);

        m_category=determineTokenCategory(m_type);
        m_precedence=precedence();
        m_info=determineOperatorAttributes();
        if(m_value.empty())m_value=value;

    }


    explicit Token(const std::pair<std::string,std::string>& var)
    {
        m_type=tokenType::CONSTANT;
        m_category=tokenCategory::NUMBER;
        bool skip{};
        if(var.second.find('(')!=std::string::npos)
        {
            if(var.second.find(')')==std::string::npos)
            {
                skip=true;
                m_value=var.second;
                m_num=sscanfWrapper(m_value+",0");
            }
            m_value=var.second;
        }
        else m_value="("+var.second+",0";
        if(!skip)
        {
            m_num=sscanfWrapper(m_value);
        }
        m_precedence=precedence();
        m_info=determineOperatorAttributes();
    }

    Token(std::string value, const Operation &op) : m_value(std::move(value)), m_type(tokenType::CUSTOMOP), m_info(op.m_info), m_category(tokenCategory::OPERATOR), m_precedence(op.m_precedence){}

    Token(const std::string &value, tokenType type)
    {
        if(type==tokenType::LIST_INDEX)
        {
            m_value=value;
            m_type=type;
            m_category=tokenCategory::SUBEXPR;
            return;
        }
        if(type==tokenType::INVALID)
        {
            m_value=value;
            m_type=type;
            m_category=tokenCategory::SUBEXPR;
            return;
        }
        if(type!=tokenType::CUSTOMFN) isMultiArgFunction(value);
        if(type==tokenType::CONSTANT)
        {
            m_value=replaceConstants(value);
            if(!globals::nonNumericalConstants.contains(m_value))
            {
                m_num=sscanfWrapper(m_value);
            }
        }
        else if(type==tokenType::NUMBER && globals::options.graph)
        {
            m_num=sscanfWrapper("("+value+",0");
            m_value=value;
        }
        if(type==tokenType::ABS)
        {
            std::string tmp=value;
            m_value.clear();
            isAbs(tmp);
        }
        if(m_value.empty()) m_value=value;
        m_type=type;
        m_category=determineTokenCategory(type);
        m_precedence=precedence();
        m_info=determineOperatorAttributes();
    }

    Token(tokenType type, const std::string& value) : Token(value,type){}

    explicit Token(cpp_complex<maxPrecision> &value) :
    m_type(tokenType::NUMBER), m_info(determineOperatorAttributes()), m_category(tokenCategory::NUMBER), m_value(value.str(maxPrecision)), m_precedence(precedence()){}


    explicit Token(graphNum value) :
    m_type(tokenType::NUMBER), m_info(determineOperatorAttributes()), m_category(tokenCategory::NUMBER), m_num(value), m_precedence(precedence()){}
    ///////////////////////////////////////////////
    template<typename T>
    [[nodiscard]] const T number(T xValue=NAN) const
    {
        if(m_type==tokenType::LIST) return NAN;
        if constexpr((std::is_same_v<T,cpp_complex<maxPrecision>> || std::is_same_v<T,graphNum>))
        {
            if(xValue.real()!=NAN && this->m_type==tokenType::VARIABLE)
            {
                return xValue;
            }

            if(m_value=="rnd" || m_value=="rndint") return NAN;

            if(m_type!=tokenType::NUMBER && m_type!=tokenType::CONSTANT) return NAN;
            if constexpr(std::is_same<T,cpp_complex<maxPrecision>>()) return static_cast<cpp_complex<maxPrecision>>(m_value);
            else if constexpr(std::is_same<T,graphNum>()) return m_num;
        }
        else return NAN;
    }
    ///////////////////////////////////////////////
    [[nodiscard]] const std::string value() const
    {
        if(!m_value.empty()) return m_value;
        else
        {
            std::ostringstream oss;
            oss.precision(std::numeric_limits<graphNumType>::digits10);
            oss<<m_num;
            return oss.str();
        }
    }
    [[nodiscard]] const tokenType type() const
    {
        return m_type;
    }
    [[nodiscard]] const tokenCategory category() const
    {
        return m_category;
    }
};
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

std::vector<Token> getTokens(const std::string&, bool resetFirstRun=false, bool noMemoize=false, const std::unordered_map<std::string, std::string> &fnCallParams=std::unordered_map<std::string, std::string>());
void parseMultiArgFunction(const std::string &input, std::vector<Token> &tokens, const std::string& functionName, size_t &i, bool &inFunctionCall, size_t argCount=1);
inline Operation getOperationFromArgs(std::string &sig, const std::string &def, pass precedence, operatorAttributes info, std::unordered_map<std::string, Operation> &operationContainer);

template<typename T=cpp_complex<maxPrecision>>
std::variant<T,List> calculation(std::vector<Token>, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams=std::unordered_map<std::string, std::string>());

std::pair<std::vector<graphNumType>,std::vector<graphNumType>> calculationCallerGraphingOld(std::vector<Token> &tokens, graphNumType xValue, graphNumType xValueMax);
[[nodiscard]] inline std::array<std::vector<graphNumType>,3> calculationCallerGraphing(std::vector<Token> &tokens, graphNumType xValue, graphNumType xValueMax, const bool graph3D);
inline std::string calculationCallerTable(std::vector<Token> &tokens, cpp_complex<maxPrecision> xValue, cpp_complex<maxPrecision> xValueMax, size_t totalCalculations);

template<typename T=cpp_complex<maxPrecision>>
T evaluateUnary(Token&, Token&, const T &xValue);

template<typename T=cpp_complex<maxPrecision>>
T evaluateBinary(Token&, Token&, Token&, const T &xValue);

template<typename T=cpp_complex<maxPrecision>>
bool evaluateArgs( const Token &arg, const T &xValue, std::vector<T>&argVals, const std::unordered_map<std::string, std::string> &fnCallParams, size_t argsToEval=SIZE_MAX);

Frac decimalToFraction(cpp_complex<maxPrecision> enumerator, size_t precision=15);

template <typename T>
T evaluateFromHex(const Token &arg);
template <typename T>
T evaluateFromBin( const Token &arg);
template <typename T>
T evaluateFromOct( const Token &arg);

template<typename T=cpp_complex<maxPrecision>> [[nodiscard]] std::variant<Token, T> evaluateAbs( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams);
template <typename T=cpp_complex<maxPrecision>> T evaluateInRange(const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams);

template<typename T> [[nodiscard]]
std::variant<Token, T> evaluateIf(const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams);
template <typename T=cpp_complex<maxPrecision>> T evaluateLog(const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams);
template <typename T=cpp_complex<maxPrecision>> T evaluateRoot(const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams);
template <typename T=cpp_complex<maxPrecision>> T evaluateMean(const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams);
template <typename T=cpp_complex<maxPrecision>> T evaluateMedian(const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams);
template <typename T=cpp_complex<maxPrecision>> T evaluateStdevp(const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams);
template <typename T=cpp_complex<maxPrecision>> T evaluateRndsel(const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams);
template <typename T=cpp_complex<maxPrecision>> T evaluateMax(const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams);
template <typename T=cpp_complex<maxPrecision>> T evaluateLeast(const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams);
template <typename T=cpp_complex<maxPrecision>> T evaluateGcf(const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams);
template <typename T=cpp_complex<maxPrecision>> T evaluateLcm(const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams);
template <typename T=cpp_complex<maxPrecision>> T evaluateRound( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams);
template <typename T=cpp_complex<maxPrecision>> T evaluateFloor( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams);
template <typename T=cpp_complex<maxPrecision>> T evaluateAtan2( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams);
template <typename T=cpp_complex<maxPrecision>> T evaluateLerp( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams);
template <typename T=cpp_complex<maxPrecision>> T evaluateSpline( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams);
template <typename T=cpp_complex<maxPrecision>> T evaluateLength( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams);

template<typename T> [[nodiscard]]
std::variant<Token, T> evaluateCustomFn( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams);


// List functions
template <typename T> Token evaluateListFn( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams, tokenType type);
template <typename T> Token evaluateRepeat( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams);
template <typename T> Token evaluateSort  ( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams);
template <typename T> Token evaluateShuffle( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams);
template <typename T> Token evaluateUnique( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams);
template <typename T> Token evaluateForeach( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams);

template<typename T> inline T sstepCmpl(T x);
template<typename T> inline T sstep(T x);
template<typename T> inline T normalize(T val, T max, T min);

bool isEmptyEquation(std::string equation);
void addSeparatorAroundDigitGroups(std::string &num, char decimalSymbol, const std::string &separator);
std::string formatNumber(std::string result, const Options &options, const bool noFractions=true, const bool noConstants=false, const int decimalPrecision=maxPrecision);

inline bool isValidName(std::string &name, bool modifyName=false);

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

[[nodiscard]] inline std::string replaceUnicode(std::string s)
{
    for(size_t i{}; i<s.length(); i++)
    {
        for(size_t j{MAX_KEYWORD_LENGTH}; j>0;  j--)
        {

            if(j>s.length()) j=s.length();
            size_t offset{};
            size_t argCount{1};
            if(globals::unicodeToAscii.contains(s.substr(i,j)))
            {
                s.replace(i,j, globals::unicodeToAscii.at(s.substr(i,j)));
            }
        }
    }
    // for(size_t i{}; i<s.length(); i++)
    // {
    //     if(s.find("≤", i) == i) s.replace(i, sizeof("≤") - 1, "<=");
    //     else if(s.find("ᵉ", i) == i) s.replace(i, sizeof("ᵉ") - 1, "ec");
    //     else if(s.find("α", i) == i) s.replace(i, sizeof("α") - 1, "a");

    //     else if(s.find("τ", i) == i) s.replace(i, sizeof("τ") - 1, "tau");
    //     else if(s.find("ξ", i) == i) s.replace(i, sizeof("ξ") - 1, "rnd");
    //     else if(s.find("∞", i) == i) s.replace(i, sizeof("∞") - 1, "inf");
    //     else if(s.find("φ", i) == i) s.replace(i, sizeof("φ") - 1, "phi");
    //     else if(s.find("√", i) == i) s.replace(i, sizeof("√") - 1, "sqrt");
    //     else if(s.find("∛", i) == i) s.replace(i, sizeof("∛") - 1, "cbrt");
    //     else if(s.find("∜", i) == i) s.replace(i, sizeof("∜") - 1, "qtrt");
    //     else if(s.find("⊕", i) == i) s.replace(i, sizeof("⊕") - 1, "XOR");
    //     else if(s.find("¬", i) == i) s.replace(i, sizeof("¬") - 1, "NOT");
    //     else if(s.find("∨", i) == i) s.replace(i, sizeof("∨") - 1, "OR");
    //     else if(s.find("∧", i) == i) s.replace(i, sizeof("∧") - 1, "AND");
    //     else if(s.find("≥", i) == i) s.replace(i, sizeof("≥") - 1, ">=");
    //     else if(s.find("−", i) == i) s.replace(i, sizeof("−") - 1, "-");
    //     else if(s.find("≠", i) == i) s.replace(i, sizeof("≠") - 1, "=!");
    //     else if(s.find("÷", i) == i) s.replace(i, sizeof("÷") - 1, "/");
    //     else if(s.find("×", i) == i) s.replace(i, sizeof("×") - 1, "crossP");
    //     else if(s.find("⋅", i) == i) s.replace(i, sizeof("⋅") - 1, "*");
    //     else if(s.find("π", i) == i) s.replace(i, sizeof("π") - 1, "pi");
    //     else if(s.find("γ", i) == i) s.replace(i, sizeof("γ") - 1, "eul");
    //     else if(s.find("ℯ", i) == i) s.replace(i, sizeof("ℯ") - 1, "e");
    //     else if(s.find("ᵉ", i) == i) s.replace(i, sizeof("ᵉ") - 1, "ec");
    //     else if(s.find("≈", i) == i) s.replace(i, sizeof("≈") - 1, "AROUND");
    //     else if(s.find("H₀", i) == i) s.replace(i, sizeof("H₀") - 1, "H0");
    //     else if(s.find("Z₀", i) == i) s.replace(i, sizeof("Z₀") - 1, "Z0");
    //     else if(s.find("U₀", i) == i) s.replace(i, sizeof("U₀") - 1, "U0");
    //     else if(s.find("mₐ", i) == i) s.replace(i, sizeof("mₐ") - 1, "ma");
    //     else if(s.find("⟨", i) == i) s.replace(i, sizeof("⟨") - 1, "langle");
    //     else if(s.find("⟩", i) == i) s.replace(i, sizeof("⟩") - 1, "rangle");
    // }
    return s;
}

inline void setupContext(const Options &options, const CustomSymbols& ctx, bool reportErrors)
{
    globals::oss.precision(maxPrecision);
    globals::error = false;

    globals::prevUserFunctions=globals::userFunctions;
    globals::prevUserOperations=globals::userOperations;
    globals::userFunctions = ctx.m_functions;
    globals::userVariables = ctx.m_variables;
    globals::userOperations = ctx.m_operations;
    globals::userLists = ctx.m_lists;

    globals::options = options;
    globals::reportErrors = reportErrors;
    globals::tempLists.clear();

    globals::points.first.clear();
    globals::points.second.first.clear();
    globals::points.second.second.clear();

    getTokens("", true);
}

#warning try to make this function obsolete soon
inline bool evaluateEquation(Options &options, bool passedInAsArg, bool reportErrors, std::string &equation, std::map<std::string, std::string> &resultHistory,
                             std::string &result, CustomSymbols& ctx)
{
    std::string initialEquation = equation;
    setupContext(options,ctx, reportErrors);
    std::ostringstream resultAsOSStream;
    resultAsOSStream.precision(maxPrecision);

    if(equation.empty())
    {
        globals::points.first.clear();
        globals::points.second.first.clear();
        globals::points.second.second.clear();
        return globals::error;
    }

    if((!options.graph && equation=="fish.") || equation=="fish") // Fish.
    {
        result += "fish.";
        globals::points.first.clear();
        globals::points.second.first.clear();
        globals::points.second.second.clear();
        return globals::error;
    }

    equation=cleanInput(replaceUnicode(equation));


    if(equation.empty())
    {
        globals::error = true;
        result += "No valid input\n";
        equation.clear();
        globals::points.first.clear();
        globals::points.second.first.clear();
        globals::points.second.second.clear();

        return globals::error;
    }

    std::vector<Token> tokens = getTokens(equation);

    if(!globals::errorMessage.empty() && !reportErrors)
    {
        globals::error = true;
        result = globals::errorMessage;
        globals::errorMessage.clear();
        resultAsOSStream.str("");
        resultAsOSStream.clear();
        equation.clear();
        tokens.clear();
        globals::points.first.clear();
        globals::points.second.first.clear();
        globals::points.second.second.clear();
        // globals::tokenMemory.clear();

        return globals::error;
    }

    bool hasX = containsX(equation, ctx);

    if(tokens.size() == 0 && !options.graph)
    {
        resultAsOSStream.str("");
        resultAsOSStream.clear();
        equation.clear();
        tokens.clear();
        globals::tokenMemory.clear();
        globals::points.first.clear();
        globals::points.second.first.clear();
        globals::points.second.second.clear();

        return globals::error;
    }

    bool resultIsNumeric{true};

    if(!hasX && !options.graph) // No x found
    {
        auto res = calculation<cpp_complex<maxPrecision>>(tokens,NAN);

        if(std::holds_alternative<List>(res))
        {
            resultIsNumeric=false;

            const auto &list = std::get<List>(res);
            resultAsOSStream<<((list.type()==tokenType::LIST) ? "[" : "⟨");
            for(size_t i{}; i<list.m_values.size(); i++)
            {
                if(options.prettyPrinting)
                {
                    resultAsOSStream<<lessetB::formatNumber(list.m_values[i], options,false,false,globals::decimalPrecision);
                }
                else resultAsOSStream<<list.m_values[i];
                if(i+1<list.m_values.size()) resultAsOSStream<<", ";
            }
            resultAsOSStream<<((list.type()==tokenType::LIST) ? "]" : "⟩");

        }
        else resultAsOSStream<<std::get<cpp_complex<maxPrecision>>(res);

        if(resultAsOSStream.str()=="nan")
        {
            globals::options.ans = "nan";
            resultAsOSStream.str("");
            resultAsOSStream.clear();
            // resultAsOSStream << "Not a Number";
        }
        else if(resultAsOSStream.str() == "-0")
        {
            globals::options.ans = '0';
            resultAsOSStream.str("");
            resultAsOSStream.clear();
            resultAsOSStream << "0";
        }
        else globals::options.ans = resultAsOSStream.str();

        for(size_t i{}; i < tokens.size(); i++)
        {
            if(globals::options.prettyPrinting &&
               (tokens.at(i).value() == "<" || tokens.at(i).value() == ">" || tokens.at(i).value() == "=" || tokens.at(i).value() == "=!" ||
                    tokens.at(i).value() == "<=" || tokens.at(i).value() == "OR" || tokens.at(i).value() == "AND" || tokens.at(i).value() == "XOR" ||
                    tokens.at(i).value() == "AROUND" || tokens.at(i).value() == ">=" || tokens.at(i).value() == "<=>" ||
                    tokens.at(i).value() == "NOT" ||  tokens.at(i).type()==tokenType::IN_RANGE))
            {

                if(resultAsOSStream.str() == "1") resultAsOSStream.str("true");
                else if(resultAsOSStream.str() == "0") resultAsOSStream.str("false");
            }
        }

        if(!reportErrors) result = resultAsOSStream.str();
        else
        {
            result += equation + "=" + resultAsOSStream.str() + '\n';
        }
    }
    else if(!options.graph)
    {
        // result="";
        std::cout.precision(maxPrecision);
        resultAsOSStream.precision(maxPrecision);
        if(options.xStep == 0) options.xStep = INFINITY;
        size_t i{};
        size_t totalCalculations = static_cast<size_t>(abs(options.xMax - options.xMin) / abs(options.xStep)) + 1;
        if(totalCalculations > 100'000)
        {
            options.xMax = options.xMin + options.xStep * 100'000;
            totalCalculations = 100'000;
        }

        for(cpp_complex<maxPrecision> xValue{options.xMin, 0}; i<totalCalculations;
            xValue += options.xStep)
        {
            i++;
            std::ostringstream xValueAsOSStream;
            if(xValue.real() > (-0.000'02) && xValue.real() < 0.000'02 && options.xStep.real() > 0.000'02) xValue = 0;
            xValueAsOSStream << xValue;
            xValue = static_cast<cpp_complex<maxPrecision>>(xValueAsOSStream.str());

            auto res = calculation<cpp_complex<maxPrecision>>(tokens, xValue);

            if(std::holds_alternative<List>(res))
            {
                resultIsNumeric=false;
                resultAsOSStream<<'[';
                const auto &list = std::get<List>(res);
                for(size_t i{}; i<list.m_values.size(); i++)
                {
                    if(options.prettyPrinting)
                    {
                        resultAsOSStream<<lessetB::formatNumber(list.m_values[i], options,false,false,globals::decimalPrecision);
                    }
                    else resultAsOSStream<<list.m_values[i];
                    if(i+1<list.m_values.size()) resultAsOSStream<<", ";
                }
                resultAsOSStream<<']';

            }
            else resultAsOSStream<<std::get<cpp_complex<maxPrecision>>(res);

            bool isNumber{true};
            if(resultAsOSStream.str()=="nan")
            {
                // resultAsOSStream.str("Not a Number");
                isNumber = false;
            }
            if(resultAsOSStream.str() == "-0")
            {
                resultAsOSStream.str("");
                resultAsOSStream.clear();
                resultAsOSStream << "0";
            }

            for(size_t i{}; i < tokens.size(); i++)
            {
                if(globals::options.prettyPrinting &&
                   (tokens.at(i).value() == "<" || tokens.at(i).value() == ">" || tokens.at(i).value() == "=" || tokens.at(i).value() == "=!" ||
                    tokens.at(i).value() == "<=" || tokens.at(i).value() == "OR" || tokens.at(i).value() == "AND" || tokens.at(i).value() == "XOR" ||
                    tokens.at(i).value() == "AROUND" || tokens.at(i).value() == ">=" || tokens.at(i).value() == "<=>" ||
                    tokens.at(i).value() == "NOT" ||  tokens.at(i).type()==tokenType::IN_RANGE))
                {
                    if(resultAsOSStream.str() == "1")
                    {
                        resultAsOSStream.str("true");
                        isNumber = false;
                    }
                    else if(resultAsOSStream.str() == "0")
                    {
                        resultAsOSStream.str("false");
                        isNumber = false;
                    };
                }
            }
            if(globals::decimalPrecision != maxPrecision && isNumber)
            {
                std::ostringstream oss;
                oss.precision(maxPrecision);
                oss << evaluateRound<cpp_complex<maxPrecision>>(Token(std::string("round(" + resultAsOSStream.str() + ",(" +
                                                                                  std::to_string(globals::decimalPrecision) + ',' +
                                                                                  std::to_string(globals::decimalPrecision) + ')'),
                                                                      tokenType::ROUND),
                                                                NAN, std::unordered_map<std::string, std::string>());
                resultAsOSStream.str("");
                resultAsOSStream << oss.str();
            }

            if(options.prettyPrinting && isNumber)
            {
                std::string n = resultAsOSStream.str();
                addSeparatorAroundDigitGroups(n, '.', globals::separator);
                resultAsOSStream.str(n);
            }

            if(globals::useDecimalComma && xValueAsOSStream.str().find('.') != std::string::npos && !globals::error)
            {
                std::string xValueStr = xValueAsOSStream.str();
                for(size_t i{}; i < xValueStr.length(); i++)
                    if(xValueStr.at(i) == '.') xValueStr.at(i) = ',';
                xValueAsOSStream.str("");
                xValueAsOSStream << xValueStr;
            }
            if(globals::useDecimalComma && resultAsOSStream.str().find(',') != std::string::npos && !globals::error)
            {
                std::string resultStr = resultAsOSStream.str();
                for(size_t i{}; i < resultStr.length(); i++)
                    if(resultStr.at(i) == ',') resultStr.at(i) = ';';
                resultAsOSStream.str("");
                resultAsOSStream << resultStr;
            }
            if(globals::useDecimalComma && resultAsOSStream.str().find('.') != std::string::npos && !globals::error)
            {
                std::string resultStr = resultAsOSStream.str();
                for(size_t i{}; i < resultStr.length(); i++)
                    if(resultStr.at(i) == '.') resultStr.at(i) = ',';
                resultAsOSStream.str("");
                resultAsOSStream << resultStr;
            }

            result += std::to_string(i);
            for(size_t spaces{}; spaces < std::to_string(totalCalculations).length() - std::to_string(i).length(); spaces++)
                result += "  ";
            result += ": ( " + xValueAsOSStream.str() + " ; " + resultAsOSStream.str() + " )\n";
            resultAsOSStream.str("");
            resultAsOSStream.clear();
        }
    }
    else if(!reportErrors && options.graph)
    {
        globals::points.first.clear();
        globals::points.second.first.clear();
        globals::points.second.second.clear();

        if(hasX)
        {
            size_t threadCount{std::thread::hardware_concurrency()};
            std::vector<std::future<std::array<std::vector<graphNumType>,3>>> results;
            results.reserve(threadCount);

            // // ImPlot3D stops rendering after 16384 points
            // if(options.graph3D && (options.xMax.real()  -  options.xMin.real()) / globals::options.xStep.real() > 16384)
            // {
            //     options.xStep=(options.xMax.real()  -  options.xMin.real())/16384;
            //     globals::options.xStep=options.xStep;
            // }
            globals::points.first.reserve(static_cast<size_t>(abs(options.xMax - options.xMin).real() / options.xStep));
            // if(globals::options.xStep==0) globals::options.xStep=DBL_EPSILON;

            for(size_t i{}; i < threadCount; i++)
            {
                graphNumType perThreadRange{abs(options.xMax - options.xMin) / threadCount};
                graphNumType thisThreadOffset{perThreadRange * i};
                graphNumType thisThreadXValue{static_cast<graphNumType>(options.xMin + thisThreadOffset)};
                results.push_back(std::async(calculationCallerGraphing, std::ref(tokens), thisThreadXValue, perThreadRange + thisThreadXValue,options.graph3D));
            }

            for(size_t i{}; i < threadCount; i++)
            {
                auto thisThreadPoints = results.at(i).get();
                globals::points.first.append_range(thisThreadPoints[0]);
                globals::points.second.first.append_range(thisThreadPoints[1]);
                globals::points.second.second.append_range(thisThreadPoints[2]);
            }
        }
        else // Graphs without x are constant and thus only need to be
             // calculated once.
        {
            auto value = calculation<graphNum>(tokens, NAN);
            if(std::holds_alternative<graphNum>(value))
            {
                globals::options.xStep *= 6; // Less points
                size_t amount = static_cast<size_t>((globals::options.xMax.real() - globals::options.xMin.real()) / globals::options.xStep.real()) + 3;
                graphNumType xValue = static_cast<graphNumType>(globals::options.xMin.real());
                globals::points.first.reserve(amount);
                globals::points.second.first.reserve(amount);
                globals::points.second.second.reserve(amount);
                auto num = std::get<graphNum>(value);
                for(size_t i{}; i < amount; i++) // A few extra points.
                {
                    globals::points.first.emplace_back(xValue);
                    globals::points.second.first.emplace_back(num.real());
                    globals::points.second.second.emplace_back(num.imag());

                    xValue += static_cast<graphNumType>(globals::options.xStep.real());
                }
            }
        }
        // if(globals::debugCout)
        // {
        //     std::cout << "Points calculated for graph " << equation << " : (" << globals::points.first.size() << " ; " << globals::points.second.size()
        //               << ")\n";
        //     globals::debugCoutUsed = true;
        // }
    }
    bool isFraction{};
    bool isKnownConstant{};
    if(options.graph) globals::error=false;
    if(!globals::errorMessage.empty() && !reportErrors)
    {
        globals::error = true;
        result = globals::errorMessage;
        globals::errorMessage.clear();
        goto cleanup;
    }

    // Show results equal to a constant as that constant
    if(resultIsNumeric && !hasX && options.prettyPrinting && globals::valueToConstant.find(resultAsOSStream.str()) != globals::valueToConstant.end())
    {
        if(equation != resultAsOSStream.str())
        {
            if(!reportErrors) result = globals::valueToConstant.find(resultAsOSStream.str())->second;
            isKnownConstant = true;
        }
    }
    if(resultIsNumeric && !hasX && resultAsOSStream.str().length() > 1 && options.prettyPrinting &&
       globals::valueToConstant.find(resultAsOSStream.str().substr(1)) != globals::valueToConstant.end())
    {
        if(equation != globals::valueToConstant.find(resultAsOSStream.str().substr(1))->second)
        {
            if(!reportErrors) result = "-" + globals::valueToConstant.find(resultAsOSStream.str().substr(1))->second;
            // else
            // {
            //     result += "-" + equation + "=" + globals::valueToConstant.find(resultAsOSStream.str().substr(1))->second + '\n';
            // }
            isKnownConstant = true;
        }
    }

    // Check for fractions
    if(resultIsNumeric && !hasX && options.fractions && isRealNumber(resultAsOSStream.str(), true) && !isKnownConstant &&
       resultAsOSStream.str().find('e') == std::string::npos)
    {
        Frac frac = decimalToFraction(static_cast<cpp_complex<maxPrecision>>(resultAsOSStream.str()));

        std::string currentResult = resultAsOSStream.str();
        resultAsOSStream.str("");
        resultAsOSStream << frac.numer << '/' << frac.denom;
        static_cast<cpp_complex<maxPrecision>>(currentResult).real();

        // Just try a couple times with more and more decimal places and see if
        // the funny spits out a reasonable fraction lmao
        for(size_t i{10}; (frac.numer == INFINITY || abs(std::get<cpp_complex<maxPrecision>>(calculation<cpp_complex<maxPrecision>>(getTokens(resultAsOSStream.str(), false, true), NAN)) -
                                                         static_cast<cpp_complex<maxPrecision>>(currentResult))
                                                             .real() >= cpp_complex<maxPrecision>(0.000000000000000000000000000000001).real()) &&
                          i <= 20;
            i++)
        {
            frac = decimalToFraction(static_cast<cpp_complex<maxPrecision>>(currentResult), i);
            resultAsOSStream.str("");
            resultAsOSStream << frac.numer << '/' << frac.denom;
        }

        if(equation != resultAsOSStream.str() &&
           // std::fmod(frac.y,10)!=0 && // Stops something like 3.307->
           // 3307/1000
           frac.denom != 1 && abs(frac.numer) != INFINITY &&
           abs(std::get<cpp_complex<maxPrecision>>(calculation<cpp_complex<maxPrecision>>(getTokens(resultAsOSStream.str(), false, true), NAN)) -
               static_cast<cpp_complex<maxPrecision>>(currentResult).real()) < cpp_complex<maxPrecision>(0.000000000000000000000000000000001).real())
        {
            isFraction = true;
            if(!reportErrors) result = resultAsOSStream.str();
            else result += equation + "=" + resultAsOSStream.str() + '\n';
        }
    }
    if(resultIsNumeric && globals::decimalPrecision != maxPrecision && !isKnownConstant && !isFraction && !hasX && !options.graph)
    {
        // Total hack. I don't care though.
        std::ostringstream oss;
        oss.precision(maxPrecision);

        oss << evaluateRound<cpp_complex<maxPrecision>>(Token(tokenType::ROUND,
                                                              std::string("round(" + result + ',' + '(' + std::to_string(globals::decimalPrecision) +
                                                                          ',' + std::to_string(globals::decimalPrecision) + "))")),
                                                        NAN, std::unordered_map<std::string, std::string>());
        result = oss.str();
    }
    if(resultIsNumeric && !hasX && !isKnownConstant) options.ans = result;
    if(resultIsNumeric && !hasX && !isKnownConstant && !options.graph && options.prettyPrinting && !isFraction && result.find('e') == std::string::npos)
    {
        addSeparatorAroundDigitGroups(result, '.', globals::separator);
    }
    if(globals::useDecimalComma && !hasX && (result.find('.') != std::string::npos || result.find(',') != std::string::npos) && !globals::error &&
       !passedInAsArg)
    {
        for(size_t i{}; i < result.length(); i++)
            if(result.at(i) == ',') result.at(i) = ';';
        for(size_t i{}; i < result.length(); i++)
            if(result.at(i) == '.') result.at(i) = ',';
    }

    for(size_t i{1}; resultIsNumeric && i < result.length() - 2 && result.length() > 2 && !globals::error && !passedInAsArg; i++)
    {
        if(std::isdigit(result.at(i - 1)) && result.at(i) == 'e' && (result.at(i + 1) == '-' || result.at(i + 1) == '+') &&
           std::isdigit(result.at(i + 2)))
        {
            result.replace(i, (result.at(i + 1) == '-') + 2 * (result.at(i + 1) == '+'), "×10^");
            i += sizeof("×10^") + result.at(i + 1) == '-';
        }
    }

    if(!hasX && !reportErrors && !options.graph)
    {
        if(!resultHistory.contains(initialEquation))
        {
            resultHistory.insert({initialEquation,result});
        }
        else resultHistory[initialEquation]=result;
    }

cleanup:
    globals::prevUserFunctions = globals::userFunctions;
    globals::prevUserOperations = globals::userOperations;
    globals::tempLists.clear();
    resultAsOSStream.str("");
    resultAsOSStream.clear();
    equation.clear();
    tokens.clear();
    // globals::tokenMemory.clear();

    globals::activeRecursions = 0;
    return globals::error;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

[[nodiscard]] inline std::pair<std::vector<graphNumType>, std::vector<graphNumType>> calculationCallerGraphingOld(std::vector<Token> &tokens, graphNumType xValue, graphNumType xValueMax)
{
    // if(threadNumber==std::thread::hardware_concurrency()-1) xValueMax+=static_cast<graphNumType>(globals::options.xStep);
    std::pair<std::vector<graphNumType>, std::vector<graphNumType>> points;
    points.second.reserve((xValueMax - xValue) / static_cast<graphNumType>(globals::options.xStep.real()));
    points.first.reserve((xValueMax - xValue) / static_cast<graphNumType>(globals::options.xStep.real()));

    for(graphNumType previousXValue{NAN}; xValue < xValueMax; xValue += static_cast<graphNumType>(globals::options.xStep.real()))
    {
        if(previousXValue == xValue) return points;
        auto res = calculation<graphNum>(tokens, xValue);
        graphNum result=NAN;
        if(std::holds_alternative<graphNum>(res))
        {
            result=std::get<graphNum>(res);
        }
        points.first.emplace_back(xValue);
        if(abs(result.imag()) == 0) points.second.emplace_back(result.real());
        else points.second.emplace_back(NAN);
        previousXValue = xValue;
    }
    return points;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

[[nodiscard]] inline std::array<std::vector<graphNumType>,3> calculationCallerGraphing(std::vector<Token> &tokens, graphNumType xValue, graphNumType xValueMax,const bool graph3D)
{
    #warning make this support multiple graphs if calculation returns a list
    // if(threadNumber==std::thread::hardware_concurrency()-1) xValueMax+=static_cast<graphNumType>(globals::options.xStep);
    std::array<std::vector<graphNumType>,3> points;
    for(auto &vec : points)
    {
        vec.reserve((xValueMax - xValue) / static_cast<graphNumType>(globals::options.xStep.real()));
    }

    for(graphNumType previousXValue{NAN}; xValue < xValueMax; xValue += static_cast<graphNumType>(globals::options.xStep.real()))
    {
        if(previousXValue == xValue) return points;
        auto res = calculation<graphNum>(tokens, xValue);
        graphNum result=NAN;
        if(std::holds_alternative<graphNum>(res))
        {
            result=std::get<graphNum>(res);
        }
        else if(std::holds_alternative<List>(res))
        {

        }
        points[0].emplace_back(xValue);
        if(graph3D)
        {
            points[1].emplace_back(result.real());
            points[2].emplace_back(result.imag());
        }
        else
        {
            if(abs(result.imag()) == 0) points[1].emplace_back(result.real());
            else points[1].emplace_back(NAN);
            points[2].emplace_back(INFINITY);
        }
        previousXValue = xValue;
    }
    return points;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

[[nodiscard]] inline bool isValidInput(const char c)
{
    return !(c=='\t' || c=='\n' || c==' ' || c=='\\' || c=='\'') && c>' ';
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void updateNestingLevel(const std::string &s, const size_t pos, int &nestingLevel)
{
    if(s[pos]=='(' || s.find("langle",pos)==pos) nestingLevel++;
    else if(s[pos]==')' || s.find("rangle",pos)==pos) nestingLevel--;
}

inline void parseMultiArgFunction(const std::string &input, std::vector<Token> &tokens, const std::string& functionName, size_t &i, bool &inFunctionCall, size_t argCount)
{
    size_t initialI{i};
    i=0;
    size_t argFound{1};
    std::string currentToken;
    int nestingLevel{};
    size_t functionNameLength{};
    functionNameLength=functionName.length();

    for(; i<input.length(); i++)
    {
        if(currentToken.empty() && (input.find(functionName, i)==i || functionName==""))
            for(; i<input.length(); i++)
            {
                if(!inFunctionCall)
                {
                    currentToken.append(functionName);
                    i+=functionNameLength;
                    inFunctionCall=true;
                    if(i==input.length()-1) continue;
                }
                if(i<input.length()-1 && input.at(i)==',' && nestingLevel==1 && input.at(i+1)!=')') argFound++;

                if((i<input.length()-1 && nestingLevel==0 && input.at(i)=='(' && input.at(i+1)==')') ||
                   (i==input.length()-1 && nestingLevel==0 && input.at(i)=='(')) argFound=0; // No arguments

                updateNestingLevel(input, i, nestingLevel);
                currentToken.push_back(input.at(i));
                if(nestingLevel==0 || i==input.length()-1)
                {
                    if(argCount>argFound && !globals::reportErrors)
                    {
                        globals::errorMessage+="Too few arguments for function \"";
                        globals::errorMessage+=functionName;
                        globals::errorMessage+="\" (Expected at least "+ std::to_string(argCount)+", found "+std::to_string(argFound)+")\n";
                        globals::error=true;
                        i+=initialI;
                    }
                    else
                    {
                        if(globals::multiArgFunctions.find(functionName)!=globals::multiArgFunctions.end())
                            tokens.emplace_back(currentToken,globals::multiArgFunctions.at(functionName));
                        else tokens.emplace_back(currentToken,tokenType::CUSTOMFN);
                        // else std::cout<<"How??\n";
                        i+=initialI;
                    }

                    return;
                }
            }
    }
    // std::cout<<"How??\n";
    i+=initialI;
    return;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// Pretty much a lexer.
[[nodiscard]] inline std::vector<Token> getTokens(const std::string &input, bool resetFirstRun, bool noMemoize, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    for(std::pair<std::string,Function> fn : globals::userFunctions)
    {
        if(globals::prevUserFunctions.find(fn.first)==globals::prevUserFunctions.end())
        {
            noMemoize=true;
            globals::tokenMemory.clear();
            break;
        }
        else if(fn.second.definition!=globals::userFunctions.at(fn.first).definition)
        {
            noMemoize=true;
            globals::tokenMemory.clear();
            break;
        }
    }
    for(std::pair<std::string,Operation> op : globals::userOperations)
    {
        if(globals::prevUserOperations.find(op.first)==globals::prevUserOperations.end())
        {
            noMemoize=true;
            globals::tokenMemory.clear();
            break;
        }
        else if(op.second.m_def!=globals::userOperations.at(op.first).m_def)
        {
            noMemoize=true;
            globals::tokenMemory.clear();
            break;
        }
    }
    if(!globals::options.graph) noMemoize=true;
    if(globals::tokenMemory.find(input)!=globals::tokenMemory.end() && !noMemoize)
    {
        return globals::tokenMemory.find(input)->second;
    }

    static bool firstRun{true};
    if(resetFirstRun)
    {
        firstRun=true;
        return std::vector<Token>();
    }

    int nestingLevel{};
    int absNestingLevel{};
    std::vector<Token> tokens{};

    std::string currentToken{};
    bool fixOffByOne{};
    bool inFunctionCall{};
    const size_t inputLen=input.length();
    for(size_t i{}; i<inputLen; i++)
    {
        // Parse |x|... or ||x|| if the user hates me... or ||||x||||. whatever.
        if(input[i]=='|' && i+1<inputLen && input[i+1]!='|')
        {
            for(;i<inputLen; i++)
            {
                if(!inFunctionCall)
                {
                    for(;input.at(i)=='|' && i+1<inputLen;i++)
                    {
                        absNestingLevel++;
                        currentToken.push_back('|');
                    }
                    inFunctionCall=true;
                }
                updateNestingLevel(input, i, nestingLevel);
                if(nestingLevel==0 && input.at(i)=='|') absNestingLevel--;
                if(absNestingLevel<0)
                {
                    globals::errorMessage+="Bad absolute value parentheses\n";
                    globals::error=true;
                    break;
                }
                if((nestingLevel==0 && absNestingLevel==0 && nestingLevel==0 && input.at(i)=='|') ||
                (i==input.length()-1))
                {

                    currentToken.push_back(input.at(i));
                    tokens.emplace_back(currentToken,tokenType::ABS);
                    // if(!(i==input.length()-1)) i++;
                    break;
                }
                else if(i==input.length()-1 && input.at(i)!='|') continue;

                currentToken.push_back(input.at(i));
            }
        }

        // Parse MultiArg Functions
        bool contin{};
        for(size_t j{MAX_KEYWORD_LENGTH}; !inFunctionCall; j--)
        {

            if(j>inputLen-i) j=inputLen-i;
            if(j<2) break;
            size_t offset{};
            size_t argCount{1};
            if(globals::multiArgFunctions.contains(input.substr(i,j)))
            {
                auto fn = globals::multiArgFunctions.find(input.substr(i,j));
                offset=fn->first.length();
                switch(fn->second)
                {
                    case tokenType::LIST_FN: argCount=0; break;
                    case tokenType::VEC_FN: argCount=0; break;
                    // case tokenType::IN_RANGE: argCount=3; break;
                    // case tokenType::RNDINT: argCount=2; break;
                    // case tokenType::ATAN2: argCount=2; break;
                    // case tokenType::MIX: argCount=3; break;
                    // case tokenType::ATAN2_SQUARED: argCount=2; break;
                    case tokenType::LIST_SIZE: argCount=0; break;
                    // case tokenType::LERP: argCount=3; break;
                    // case tokenType::SPLINE: argCount=5; break;
                    default: break;
                }

                if(i+offset<inputLen && input.at(i+offset)=='(')
                {
                    parseMultiArgFunction(input.substr(i),tokens,input.substr(i,offset),i,inFunctionCall, argCount);
                    contin=true;
                }
                if(i>=inputLen)
                {
                    globals::error=true;
                    return std::vector<Token>();
                }

            }
        }
        if(contin) {inFunctionCall=false; continue;}

        // Custom functions
        for(size_t j{MAX_KEYWORD_LENGTH}; !inFunctionCall && j>0; j--)
        {
            if(j>inputLen-i) j=inputLen-i;
            size_t offset{};
            if(globals::userFunctions.find(input.substr(i,j))!=globals::userFunctions.end() && input.substr(i,j)!=globals::options.definesFunction)
            {
                offset=globals::userFunctions.find(input.substr(i,j))->first.length();

                if(i+offset<inputLen && input.at(i+offset)=='(')
                {
                    parseMultiArgFunction(input, tokens, input.substr(i,j), i, inFunctionCall,globals::userFunctions.at(input.substr(i,j)).argc);
                    contin=true;
                }
                currentToken.clear();
                break;
            }

        }
        if(contin) {inFunctionCall=false; continue;}

        // Parse Subexpression (or complex number written as (real,imag) )
        if(currentToken.empty() && input.at(i)=='(')
            for(; i<input.length(); i++)
            {
                updateNestingLevel(input, i, nestingLevel);
                if(nestingLevel!=0)currentToken.push_back(input.at(i));
                if(nestingLevel==0 || i==inputLen-1) break;
            }
        if(currentToken.empty() && input.find("langle",i)==i)
        {
            bool hasAdded{};
            for(i+=sizeof("langle")-1, nestingLevel++; i<input.length(); i++)
            {
                if(input.find("langle",i)==i)
                {
                    currentToken.append("langle");
                    i+=sizeof("langle")-2;
                    nestingLevel++;
                    continue;
                }
                else if(input.find("rangle",i)==i)
                {
                    if(nestingLevel>1) currentToken.append("rangle");
                    i+=sizeof("rangle")-2;
                    nestingLevel--;
                    continue;
                }
                if(nestingLevel!=0)currentToken.push_back(input.at(i));
                if(nestingLevel==0 || i==inputLen-1)
                {
                    hasAdded=true;
                    tokens.emplace_back("vec("+currentToken+")",tokenType::VEC_FN);
                    currentToken.clear();
                    i--;
                    break;
                }
            }
            if(!hasAdded)
            {
                tokens.emplace_back("vec("+currentToken+")",tokenType::VEC_FN);
                currentToken.clear();
                i--;
                break;
            }
            continue;
        }

        // Parse List Index
        if(currentToken.empty() && i<inputLen && input.at(i)=='[')
        {
            i++;
            for(; i<input.length(); i++)
            {
                if(input.at(i)=='[')
                {
                    globals::error=true;
                    globals::errorMessage+="Bad List Index Expression\n";

                }
                if(input.at(i)==']') break;
                currentToken.push_back(input.at(i));
                if(i==inputLen-1) break;
            }
            if(!currentToken.length())
            {
                globals::error=true;
                globals::errorMessage+="Empty List Index Expression\n";

            }
            tokens.emplace_back(currentToken,tokenType::LIST_INDEX);
            currentToken.clear();
            continue;
        }

        if(fnCallParams!=std::unordered_map<std::string, std::string>())
        {
            std::string candidate;
            int j{MAX_KEYWORD_LENGTH};
            if(j>inputLen-i) j=inputLen-i;
            for(; j>0; j--) // Check short substrs ahead of where you are in equation in descending size and match against function argument names
            {
                candidate=input.substr(i,j);

                if(fnCallParams.find(candidate)!=fnCallParams.end())
                {
                    currentToken=" ";
                    inFunctionCall=true;
                    tokens.emplace_back(std::pair<std::string,std::string>(candidate,fnCallParams.at(candidate)));
                    i+=j-1;
                    break;
                }
            }
        }

        // Parse other symbols
        if(currentToken.empty())
        {
            std::string candidate;
            size_t j{MAX_KEYWORD_LENGTH};
            if(j>inputLen-i) j=inputLen-i;
            for(; j>0; j--) // Check short substrs ahead of where you are in equation in descending size and match against known symbols
            {
                candidate=input.substr(i,j);
                if(globals::symbols.contains(candidate) ||
                   globals::userVariables.contains(candidate)||
                   globals::userOperations.contains(candidate) ||
                   globals::userLists.contains(candidate) ||
                   globals::tempLists.contains(currentToken))
                {
                    currentToken=candidate;
                    if(globals::symbols.contains(candidate))
                    {
                        tokens.emplace_back(currentToken,globals::symbols.at(candidate));
                    }
                    else if(globals::userOperations.contains(candidate))
                    {
                        tokens.emplace_back(currentToken,globals::userOperations.at(candidate));
                    }
                    else if(globals::userLists.contains(candidate) || globals::tempLists.contains(currentToken))
                    {
                        tokens.emplace_back(currentToken,tokenType::LIST);
                    }
                    else tokens.emplace_back(currentToken,tokenType::CONSTANT);
                    i+=j-1;
                    break;
                }
            }
            if(!currentToken.empty())
            {
                currentToken.clear();
                continue;
            }
        }

        // Parse Number
        if(currentToken.empty())
        {
            bool seenE{};
            bool seenDecimalPoint{};
            for(; (i<inputLen && std::isdigit(input[i])) || // 5

                ( i+1<inputLen && input[i]=='.' && !seenDecimalPoint && std::isdigit(input[i+1]) ) || // .5

                (inputLen>2 && i>0 && std::isdigit(input[i-1]) && input[i]=='e' && !seenE &&
                ((i<inputLen-2 && ( (input[i+1]=='+' || input[i+1]=='-') && std::isdigit(input[i+2]) )) || // 5e±5
                 (i<inputLen-1 && std::isdigit(input[i+1])))) // 5e5

                ; i++)

            // I am deeply sorry.
            {

                fixOffByOne=true;
                if(input[i]=='.') seenDecimalPoint=true;
                if(i+1<inputLen &&
                (input.at(i)=='e' &&
                (input.at(i+1)=='+' || input.at(i+1)=='-' || std::isdigit(input.at(i+1)))))
                {
                    seenE=true;
                    currentToken.push_back(input.at(i));
                    i++;
                }
                currentToken.push_back(input.at(i));
            }
            if(fixOffByOne)
            {
                tokens.emplace_back(currentToken,tokenType::NUMBER);
                currentToken.clear();
                fixOffByOne=false;
                i--;
                continue;
            }
        }

        if(inFunctionCall) currentToken.clear();
        if(!currentToken.empty()) tokens.emplace_back(currentToken);
        else if(!inFunctionCall) tokens.emplace_back("",tokenType::INVALID);
        currentToken.clear();
        inFunctionCall=false;
    }
    if(!currentToken.empty()) tokens.emplace_back(currentToken);
    if(firstRun) firstRun=false;


    if(tokens.size()==0) return tokens;
    // Remove some stray operators
    for(size_t i{}; i<tokens.size(); i++)
    {
        if(tokens.at(0).category()==tokenCategory::OPERATOR && !(tokens.at(0).opAttribs()&U_PREFIX)) tokens.erase(tokens.begin());
        else break;
    }

    // Implicit parentheses around single argument functions
    {
        std::string newSubexpr="(";
        bool disallowMinus{};
        for(size_t i{1}; i<tokens.size(); i++)
        {
            if(
                (tokens.at(i-1).type()==tokenType::FUNCTION ||
                 (tokens.at(i-1).type()==tokenType::CUSTOMOP && tokens.at(i-1).opAttribs()==FUNCTION_LIKE && tokens.at(i-1).precedence()==FUNCTIONS)
                ) &&
                (
                 (tokens.at(i).category()==tokenCategory::NUMBER || (tokens.at(i).category()==tokenCategory::OPERATOR && tokens.at(i).precedence()<UNARY_MINUS)) ||
                 (tokens.at(i).value()=="-" && !disallowMinus && i+1<tokens.size() && tokens.at(i+1).category()==tokenCategory::NUMBER) ||
                 ((tokens.at(i).value()=="**" || tokens.at(i).value()=="^") && i+1<tokens.size() && tokens.at(i+1).category()==tokenCategory::NUMBER)
                )
                && (i+1==tokens.size() || tokens.at(i).category()!=tokenCategory::SUBEXPR)
              )
            {
                disallowMinus=true;
                newSubexpr.append(tokens.at(i).value());
                tokens.erase(tokens.begin()+i);
                i--;

            }
            else if(newSubexpr.length()>1)
            {
                tokens.insert(tokens.begin()+i, Token(newSubexpr,tokenType::SUBEXPR));
                newSubexpr="(";
                disallowMinus=false;
            }

        }
        if(newSubexpr.length()>1)
        {
            tokens.insert(tokens.end(), Token(newSubexpr,tokenType::SUBEXPR));
        }
    }
    while(tokens.size() && tokens[tokens.size()-1].type()==tokenType::INVALID) tokens.pop_back();

    // Implicit multiplication, removing unary plus, so on
    for(size_t i{1}; i<tokens.size(); i++)
    {
        using enum tokenCategory;

        // Example: 3-3 -> 3+-3, (expr)-3 -> (expr)+-3
        // Reason: Binary minus is a lie lol
        if(tokens.at(i).value() == "-" && ((tokens.at(i - 1).category() == NUMBER || tokens.at(i - 1).category() == LIST || tokens.at(i - 1).category() == SUBEXPR) ||
                                             (tokens.at(i - 1).opAttribs() & U_POSTFIX)))
            tokens.emplace(tokens.begin() + i++, Token(tokenType::BINARYOP, "+"));

        // Delete unary plus since it does jack
        if(tokens.at(i).value() == "+" && (tokens.at(i - 1).category() != NUMBER && tokens.at(i - 1).category() != LIST ) && (!(tokens.at(i - 1).opAttribs() & U_POSTFIX)) && tokens.at(i - 1).category() != SUBEXPR)
            tokens.erase(tokens.begin() + i--);
    }

    for(size_t i{1}; i < tokens.size(); i++)
    {
        if(i < 1) continue;
        if(tokens.at(i).opAttribs() & BINARY && tokens.at(i - 1).opAttribs() & BINARY) // Example: 3**/3-> 3**3
        {
            tokens.erase(tokens.begin() + i--);
        }
        if(i > 0 && tokens.at(i).value() == "-" && tokens.at(i - 1).value() == "-")
        {
            tokens.erase(tokens.begin() + i - 1, tokens.begin() + i + 1);
            i -= 2;
        }
    }
    for(int i{static_cast<int>(tokens.size()) - 1}; i >= 0; i--)
    {
        if(tokens.at(i).value() == "-" || tokens.at(i).opAttribs() & BINARY || tokens.at(i).type() == tokenType::FUNCTION)
            tokens.erase(tokens.begin() + i);

        else break;
    }

    if(globals::errorMessage.empty() && !noMemoize && fnCallParams.empty()) globals::tokenMemory.emplace(input,tokens);
    return tokens;
}


////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

template <typename T>
void handlePostfixUnary(std::vector<Token> &tokens, int &i, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    T evaluatedUnary = evaluateUnary<T>(tokens.at(i), tokens.at(i + 1), xValue);
    tokens.at(i) = Token(evaluatedUnary);
    tokens.erase(tokens.begin() + i + 1);
    i--;
}

template <typename T>
void handlePrefixUnary(std::vector<Token> &tokens, int &i, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    T evaluatedUnary = evaluateUnary<T>(tokens.at(i), tokens.at(i - 1), xValue);
    tokens.at(i - 1) = Token(evaluatedUnary);
    tokens.erase(tokens.begin() + i);
    i--;
}

template <typename T>
void handleBinary(std::vector<Token> &tokens, int &i, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    T evaluatedBinary = evaluateBinary<T>(tokens.at(i - 2), tokens.at(i - 1), tokens.at(i), xValue);
    tokens.at(i - 2) = Token(evaluatedBinary);
    tokens.erase(tokens.begin() + i - 1, tokens.begin() + i + 1);
    i -= 2;
}

const List getListFromToken(Token &tok)
{
    if(tok.category()!=tokenCategory::LIST) return {};
    if(globals::userLists.contains(tok.value()))
    {
        return globals::userLists[tok.value()];
    }
    else if(globals::tempLists.contains(tok.value()))
    {
        List list;
        globals::tempLists.cvisit(tok.value(), [&](const auto& val){list=val.second;});
        // globals::tempLists.erase(tok.value());
        return list;
    }
    return {};

}

template <typename T>
std::string numToString(T n)
{
    if constexpr (std::is_same_v<T, boost::multiprecision::number<boost::multiprecision::backends::cpp_bin_float<100>>>) // Called by full name to avoid substitution failure
    {
        return n.str();
    }
    else if constexpr (std::is_same_v<T, cpp_complex<maxPrecision>>)
    {
        return n.str();
    }
    else if constexpr (std::is_same_v<T, graphNum>) return std::format("({},{})",n.real(),n.imag());
    else return std::to_string(n);
}

template <typename T>
void handlePostfixUnaryList(std::vector<Token> &tokens, int &i, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    tokenType resultType = tokens[i].type();
    auto res = evaluateUnaryList<T>(tokens.at(i), tokens.at(i+1), xValue);
    if(std::holds_alternative<Token>(res))
    {
        Token evaluatedUnary=Token(std::get<Token>(res).value(),resultType);
        tokens.at(i)=evaluatedUnary;
    }
    else if(std::holds_alternative<T>(res))
    {
        T evaluatedUnary=std::get<T>(res);
        tokens.at(i)=Token(evaluatedUnary);
    }
    tokens.erase(tokens.begin() + i+1);
    i--;
}

template <typename T>
void handlePrefixUnaryList(std::vector<Token> &tokens, int &i, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    tokenType resultType = tokens[i].type();
    auto res = evaluateUnaryList<T>(tokens.at(i), tokens.at(i-1), xValue);
    if(std::holds_alternative<Token>(res))
    {
        Token evaluatedUnary=Token(std::get<Token>(res).value(),resultType);
        tokens.at(i-1)=evaluatedUnary;
    }
    else if(std::holds_alternative<T>(res))
    {
        T evaluatedUnary=std::get<T>(res);
        tokens.at(i-1)=Token(evaluatedUnary);
    }
    tokens.erase(tokens.begin() + i);
    i--;
}

template<typename T>
void handleBinaryList(std::vector<Token> &tokens, int &i, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    // This code is peak laziness slop
    std::string name;
    tokenType resultType{tokenType::LIST}; // Prevent type decay from vector to list
    for(size_t j{}; j<=2; j+=2)
    {
        if(tokens[i-j].category()!=tokenCategory::LIST)
        {
            resultType=tokens[i-(2-j)].type();
            T num = tokens[i-j].number(xValue);
            size_t n = getListFromToken(tokens[i-(2-j)]).m_values.size();
            List asList;
            std::string asStr = numToString(num);
            for(size_t i{}; i<n; i++)
            {
                asList.m_values.emplace_back(asStr);
            }
            name = std::format("\\{}",globals::tempLists.size());
            tokens[i-j]={name,tokenType::LIST};
            globals::tempLists.emplace(name,asList);
        }
    }
    if(tokens[i-2].type()==tokenType::VECTOR && tokens[i].type()==tokenType::VECTOR) resultType=tokenType::VECTOR;

    auto res = evaluateBinaryList<T>(tokens.at(i-2), tokens.at(i-1), tokens.at(i), xValue);
    if(std::holds_alternative<Token>(res))
    {
        Token evaluatedBinary=Token(std::get<Token>(res).value(),resultType);
        tokens.at(i-2)=evaluatedBinary;
    }
    else if(std::holds_alternative<T>(res))
    {
        T evaluatedBinary=std::get<T>(res);
        tokens.at(i-2)=Token(evaluatedBinary);
    }
    tokens.erase(tokens.begin()+i-1,tokens.begin()+i+1);
    i-=2;
    // if(!name.empty())
    //     globals::tempLists.erase(name);
}

template<typename T> [[nodiscard]]
T evaluateCustomBinary(Token &numberTokenLeft, Token &operation, Token &numberTokenRight, const T &xValue)
{
    if(globals::userOperations.find(operation.value())==globals::userOperations.end()) return NAN;

    globals::activeRecursions++;
    if(globals::activeRecursions>700)
    {
        globals::error=true;
        globals::errorMessage+="Exceeded recusion limit\n";
        return NAN;
    }

    std::unordered_map<std::string,std::string> params{};

    Operation op = globals::userOperations.at(operation.value());

    std::ostringstream oss;
    if constexpr(std::is_same_v<T, graphNum>) oss.precision(15);
    else oss.precision(maxPrecision);
    oss<<numberTokenLeft.number(xValue);
    params.emplace(op.m_argNames[0],oss.str());
    oss.str("");
    oss<<numberTokenRight.number(xValue);
    params.emplace(op.m_argNames[1],oss.str());
    std::vector<Token> tokens=getTokens(globals::userOperations.find(operation.value())->second.m_def,false,true,params);

    T result = std::get<T>(calculation(tokens, xValue,params));
    globals::activeRecursions--;
    return result;
}

template<typename T> [[nodiscard]]
T evaluateCustomUnary(Token &number, Token &operation, const T &xValue)
{

    if(globals::userOperations.find(operation.value())==globals::userOperations.end()) return NAN;
    globals::activeRecursions++;
    if(globals::activeRecursions>700)
    {
        globals::error=true;
        globals::errorMessage+="Exceeded recusion limit\n";
        return NAN;
    }
    std::unordered_map<std::string,std::string> params{};
    static Operation op = globals::userOperations.at(operation.value());

    std::ostringstream oss;

    if constexpr(std::is_same_v<T, graphNum>) oss.precision(15);
    else oss.precision(maxPrecision);
    oss<<number.number(xValue);
    params.emplace(op.m_argNames[0],oss.str());
    std::vector<Token> tokens=getTokens(globals::userOperations.find(operation.value())->second.m_def,false,true,params);

    T result = std::get<T>(calculation(tokens, xValue,params));
    globals::activeRecursions--;
    return result;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

template<typename T>
std::variant<T,List> calculation(std::vector<Token> tokens, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    if constexpr((std::is_same_v<T,cpp_complex<maxPrecision>> || std::is_same_v<T,graphNum>))
    {
        if(tokens.size()==0) return NAN;

        std::ostringstream resultAsOSStream;
        if constexpr(std::is_same_v<T,graphNum>)
            resultAsOSStream.precision(std::numeric_limits<T>::digits10);
        else resultAsOSStream.precision(maxPrecision);

        // Replace ans, rnd, rndint with numbers
        for(size_t i{}; i<tokens.size(); i++)
        {
            if(tokens.at(i).type()==tokenType::CONSTANT)
            {
                if(tokens.at(i).value()=="ans")
                {
                    tokens.at(i)=Token(globals::options.ans);
                }
                else if(tokens.at(i).value()=="rnd" || tokens.at(i).value()=="rndint")
                {
                    std::uniform_real_distribution<> graphNumTypeDist(0,1);
                    resultAsOSStream<<graphNumTypeDist(globals::randomMt);
                    std::string randomAsStr {resultAsOSStream.str()};
                    if(tokens.at(i).value()=="rndint" && randomAsStr.find('.')!=std::string::npos) // To get random integers, it literally deletes the decimal point
                    {
                        randomAsStr.erase(randomAsStr.find('.'), 1);
                    }
                    tokens.at(i)=Token(randomAsStr,tokenType::NUMBER);
                    resultAsOSStream.str("");
                    resultAsOSStream.clear();
                }
            }
        }

        resultAsOSStream.str("");
        resultAsOSStream.clear();

        if(tokens.size()==1 && tokens.at(0).category()==tokenCategory::NUMBER)
        {
            return tokens.at(0).number(xValue);
        }
        if(tokens.size()==1 && tokens.at(0).type()==tokenType::INVALID)
        {
            return NAN;
        }

        size_t pass{SUBEXPRESSIONS};
        for(; pass<=CS18 && !globals::error && (tokens.size()>1 || tokens.at(0).category()==tokenCategory::SUBEXPR); pass++)
        {
            for(int i{}; i<tokens.size() && !globals::error; i++) // Stop trying when error found
            {
                // std::cout<<tokens.at(i).value()<<"  |  Info: "<<static_cast<size_t>(tokens.at(i).opAttribs())<<"  |  Precedende: "<<tokens.at(i).precedence()<<std::endl;

                auto handleOperators = [pass](std::vector<Token> &tokens, int &i, const T &xValue, size_t precedence, bool rightAssociate, const std::unordered_map<std::string, std::string> &fnCallParams)
                {
                    if((pass==MULTIPLICATION_IMPLICIT && globals::options.prioritizeImplicitMultiplication) || (pass==MULTIPLICATION && !globals::options.prioritizeImplicitMultiplication))
                    {
                        if(i>0 && tokens[i-1].category()==tokenCategory::NUMBER && tokens[i].category()==tokenCategory::NUMBER)
                        {
                            static Token mul("h*",tokenType::BINARYOP);
                            T evaluatedBinary=evaluateBinary<T>(tokens.at(i-1), mul, tokens.at(i), xValue);
                            tokens.at(i-1)=Token(evaluatedBinary);
                            tokens.erase(tokens.begin()+i);
                            i--;
                        }
                        if(i>0 && (tokens[i-1].category()==tokenCategory::NUMBER && tokens[i].category()==tokenCategory::LIST ||
                                   tokens[i-1].category()==tokenCategory::LIST && tokens[i].category()==tokenCategory::NUMBER ||
                                   tokens[i-1].category()==tokenCategory::LIST && tokens[i].category()==tokenCategory::LIST))
                        {
                            if((tokens[i-1].type()==tokenType::VECTOR && tokens[i].type()==tokenType::VECTOR))
                            {
                                tokens[i-1]=Token(NAN);
                                tokens.erase(tokens.begin()+i);
                                i--;
                                return;
                            }
                            tokens.insert(tokens.begin()+i,{"*",tokenType::BINARYOP});
                            i++;
                            handleBinaryList(tokens,i,xValue,fnCallParams);
                        }
                    }
                    if (i>1 &&
                        tokens.at(i-1).opAttribs()==BINARY+(rightAssociate ? R_ASSOCIATIVE : L_ASSOCIATIVE) &&
                        precedence==tokens.at(i-1).precedence() && tokens.at(i-2).category()==tokenCategory::NUMBER && tokens.at(i).category()==tokenCategory::NUMBER)
                    {
                        handleBinary(tokens,i,xValue,fnCallParams);
                    }
                    if (i>0 &&
                        tokens.at(i-1).opAttribs()==U_PREFIX+(rightAssociate ? R_ASSOCIATIVE : L_ASSOCIATIVE) &&
                        precedence==tokens.at(i-1).precedence() && tokens.at(i).category()==tokenCategory::NUMBER)
                    {
                        handlePrefixUnary(tokens,i,xValue,fnCallParams);
                        if(rightAssociate) i++;
                    }
                    if (i+1<tokens.size() &&
                        tokens.at(i+1).opAttribs()==U_POSTFIX+(rightAssociate ? R_ASSOCIATIVE : L_ASSOCIATIVE) &&
                        precedence==tokens.at(i+1).precedence() && tokens.at(i).category()==tokenCategory::NUMBER)
                    {
                        handlePostfixUnary(tokens,i,xValue,fnCallParams);
                        if(rightAssociate) i++;
                    }


                    if (i>1 &&
                        tokens.at(i-1).opAttribs()==BINARY+(rightAssociate ? R_ASSOCIATIVE : L_ASSOCIATIVE) &&
                        precedence==tokens.at(i-1).precedence() &&
                        (tokens.at(i-2).category()==tokenCategory::LIST && tokens.at(i).category()==tokenCategory::LIST ||
                         tokens.at(i-2).category()==tokenCategory::NUMBER && tokens.at(i).category()==tokenCategory::LIST ||
                         tokens.at(i-2).category()==tokenCategory::LIST && tokens.at(i).category()==tokenCategory::NUMBER))
                    {
                        handleBinaryList(tokens,i,xValue,fnCallParams);
                    }
                    if (i>0 &&
                        tokens.at(i-1).opAttribs()==U_PREFIX+(rightAssociate ? R_ASSOCIATIVE : L_ASSOCIATIVE) &&
                        precedence==tokens.at(i-1).precedence() && tokens.at(i).category()==tokenCategory::LIST)
                    {
                        handlePrefixUnaryList(tokens,i,xValue,fnCallParams);
                        if(rightAssociate) i++;
                    }
                    if (i+1<tokens.size() &&
                        tokens.at(i+1).opAttribs()==U_POSTFIX+(rightAssociate ? R_ASSOCIATIVE : L_ASSOCIATIVE) &&
                        precedence==tokens.at(i+1).precedence() && tokens.at(i).category()==tokenCategory::LIST)
                    {
                        handlePostfixUnaryList(tokens,i,xValue,fnCallParams);
                        if(rightAssociate) i++;
                    }

                };

                if(pass!=SUBEXPRESSIONS) handleOperators(tokens,i,xValue,pass,false,fnCallParams);
                if(i<0) continue;


                if(pass!=SUBEXPRESSIONS && tokens.at(i).opAttribs()&R_ASSOCIATIVE && tokens.at(i).precedence()==pass)
                {
                    for(i=tokens.size()-1; i>=0; i--)
                    {
                        // Account something like x^-1
                        if(i>1 && (tokens.at(i-2).value()=="^" || tokens.at(i-2).value()=="**") && tokens.at(i-1).value()=="-" && tokens.at(i).category()==tokenCategory::NUMBER)
                        {
                            handlePrefixUnary(tokens,i,xValue,fnCallParams);
                        }
                        handleOperators(tokens,i,xValue,pass,true,fnCallParams);
                    }
                    i=tokens.size()-1;
                    continue;
                }
                if(pass==SUBEXPRESSIONS)
                {
                    if(i>0 && tokens.at(i-1).category()==tokenCategory::LIST && tokens.at(i).type()==tokenType::LIST_INDEX)
                    {
                        T indexFlt{NAN};
                        try
                        {
                            indexFlt=std::get<T>(calculation<T>(getTokens(tokens.at(i).value(),false,false,fnCallParams), xValue, fnCallParams));
                        }
                        catch(const std::bad_variant_access& ex)
                        {
                            return NAN;
                        }
                        if(indexFlt.real()>SIZE_MAX || indexFlt.real()<0 || indexFlt.real()!=indexFlt.real()) return NAN;
                        auto index = static_cast<size_t>(indexFlt.real()-(globals::oneIndexing));

                        if(globals::tempLists.contains(tokens[i-1].value()))
                        {
                            List list;
                            globals::tempLists.cvisit(tokens[i-1].value(), [&](const auto& val){list=val.second;});
                            // globals::tempLists.erase(tokens[i-1].value());
                            if(index>=list.m_values.size()) return NAN;
                            auto num = list.get<T>(index);
                            tokens[i-1]=Token(num);
                            tokens.erase(tokens.cbegin()+i);
                        }
                        else
                        {
                            if(index>=globals::userLists[tokens[i-1].value()].m_values.size()) return NAN;
                            auto num = globals::userLists[tokens[i-1].value()].get<T>(index);
                            tokens[i-1]=Token(num);
                            tokens.erase(tokens.cbegin()+i);
                        }
                    }
                    else if(tokens.at(i).category()==tokenCategory::SUBEXPR)
                    {
                        T evaluatedSubexpr{NAN};
                        globals::activeRecursions++;
                        if(globals::activeRecursions>2000)
                        {
                            if(!globals::options.graph)
                            {
                                if(globals::activeRecursions<10000)
                                {
                                    globals::error=true;
                                    globals::errorMessage+="Exceeded recusion limit\n";
                                }
                                globals::activeRecursions=10000;
                                return NAN;
                            }
                            else if((1.5*(xValue!=xValue))+0.5*globals::threadCount*(xValue==xValue))
                            {
                                globals::error=true;
                                globals::activeRecursions--;
                                return NAN;
                            }
                        }

                        switch(tokens.at(i).type())
                        {
                            case tokenType::SUBEXPR:
                            {
                                auto res = calculation(getTokens(tokens.at(i).value(),false,false,fnCallParams), xValue, fnCallParams);
                                if(std::holds_alternative<List>(res))
                                {
                                    auto name = std::format("\\{}",globals::tempLists.size());
                                    auto list = std::get<List>(res);
                                    globals::tempLists.emplace(name,list);
                                    tokens[i]=Token(name,list.type());
                                    goto skipAssignment;
                                }
                                else evaluatedSubexpr=std::get<T>(res);
                                break;
                            }
                            case tokenType::ABS:
                            {
                                auto res = evaluateAbs(tokens[i], xValue, fnCallParams);
                                if(std::holds_alternative<Token>(res))
                                {
                                    tokens[i]=std::get<Token>(res);
                                    goto skipAssignment;
                                }
                                else evaluatedSubexpr=std::get<T>(res);
                                break;
                            }
                            case tokenType::DIFF:    evaluatedSubexpr=evaluateDiff(tokens.at(i), xValue, fnCallParams); break;
                            case tokenType::MEAN:    evaluatedSubexpr=evaluateMean(tokens.at(i), xValue, fnCallParams); break;
                            case tokenType::MEDIAN:  evaluatedSubexpr=evaluateMedian(tokens.at(i), xValue, fnCallParams); break;
                            case tokenType::STDEVP:  evaluatedSubexpr=evaluateStdevp(tokens.at(i), xValue, fnCallParams); break;
                            case tokenType::MAX:     evaluatedSubexpr=evaluateMax(tokens.at(i), xValue, fnCallParams); break;
                            case tokenType::MIX:     evaluatedSubexpr=evaluateMix(tokens.at(i), xValue, fnCallParams); break;
                            case tokenType::CUSTOMFN:
                            {
                                auto res = evaluateCustomFn(tokens[i], xValue, fnCallParams);
                                if(std::holds_alternative<Token>(res))
                                {
                                    tokens[i]=std::get<Token>(res);
                                    goto skipAssignment;
                                }
                                else evaluatedSubexpr=std::get<T>(res);
                                break;
                            }
                            case tokenType::SABS:    evaluatedSubexpr=evaluateSabs(tokens.at(i), xValue, fnCallParams); break;
                            case tokenType::ATAN2:   evaluatedSubexpr=evaluateAtan2(tokens.at(i), xValue, fnCallParams); break;
                            case tokenType::ATAN2_SQUARED:
                            {
                                evaluatedSubexpr=evaluateAtan2(tokens.at(i), xValue, fnCallParams);
                                evaluatedSubexpr*=evaluatedSubexpr;
                                break;
                            }
                            case tokenType::GCF:     evaluatedSubexpr=evaluateGcf(tokens.at(i), xValue, fnCallParams); break;
                            case tokenType::LCM:     evaluatedSubexpr=evaluateLcm(tokens.at(i), xValue, fnCallParams); break;
                            case tokenType::MIN:     evaluatedSubexpr=evaluateMin(tokens.at(i), xValue, fnCallParams); break;
                            case tokenType::RNDSEL:  evaluatedSubexpr=evaluateRndsel(tokens.at(i), xValue, fnCallParams); break;
                            case tokenType::RNDINT:  evaluatedSubexpr=evaluateRndint(tokens.at(i), xValue, fnCallParams); break;
                            case tokenType::ROUND:   evaluatedSubexpr=evaluateRound(tokens.at(i), xValue, fnCallParams); break;
                            case tokenType::TRUNC:   evaluatedSubexpr=evaluateTrunc(tokens.at(i), xValue, fnCallParams); break;
                            case tokenType::ROOT:    evaluatedSubexpr=evaluateRoot(tokens.at(i), xValue, fnCallParams); break;
                            case tokenType::LOG:     evaluatedSubexpr=evaluateLog(tokens.at(i), xValue, fnCallParams); break;
                            case tokenType::IF:
                            {
                                auto res = evaluateIf(tokens[i], xValue, fnCallParams);
                                if(std::holds_alternative<Token>(res))
                                {
                                    tokens[i]=std::get<Token>(res);
                                    goto skipAssignment;
                                }
                                else evaluatedSubexpr=std::get<T>(res);
                                break;
                            }
                            case tokenType::FROM_HEX:evaluatedSubexpr=evaluateFromHex<T>(tokens.at(i)); break;
                            case tokenType::FROM_BIN:evaluatedSubexpr=evaluateFromBin<T>(tokens.at(i)); break;
                            case tokenType::FROM_OCT:evaluatedSubexpr=evaluateFromOct<T>(tokens.at(i)); break;
                            case tokenType::IN_RANGE:evaluatedSubexpr=evaluateInRange(tokens.at(i), xValue, fnCallParams); break;
                            case tokenType::LIST_SIZE: evaluatedSubexpr=evaluateLength<T>(tokens.at(i), xValue, fnCallParams); break;
                            case tokenType::LERP: evaluatedSubexpr=evaluateLerp(tokens[i], xValue, fnCallParams); break;
                            case tokenType::SPLINE: evaluatedSubexpr=evaluateSpline(tokens[i], xValue, fnCallParams); break;
                            case tokenType::LIST_FN: tokens[i]=evaluateListFn(tokens[i],xValue,fnCallParams, tokenType::LIST); goto skipAssignment;
                            case tokenType::VEC_FN: tokens[i]=evaluateListFn(tokens[i],xValue,fnCallParams, tokenType::VECTOR); goto skipAssignment;
                            case tokenType::REPEAT: tokens[i]=evaluateRepeat(tokens[i],xValue,fnCallParams); goto skipAssignment;
                            case tokenType::SORT: tokens[i]=evaluateSort(tokens[i],xValue,fnCallParams); goto skipAssignment;
                            case tokenType::SHUFFLE: tokens[i]=evaluateShuffle(tokens[i],xValue,fnCallParams); goto skipAssignment;
                            case tokenType::UNIQUE: tokens[i]=evaluateUnique(tokens[i],xValue,fnCallParams); goto skipAssignment;
                            case tokenType::FOREACH: tokens[i]=evaluateForeach(tokens[i],xValue,fnCallParams); goto skipAssignment;
                            default:{}
                        }
                        tokens.at(i)=Token(evaluatedSubexpr);
                        skipAssignment:
                        globals::activeRecursions--;
                    }
                }
            }
        }
        // if(globals::activeRecursions>0) globals::activeRecursions--;
        if(tokens.size()==1)
        {

            if( tokens.at(0).number(xValue)==T(-0)) tokens.at(0)=Token(tokenType::NUMBER,"0");
            if( tokens.at(0).type()==tokenType::VARIABLE) return xValue;
            if((tokens.at(0).type()==tokenType::NUMBER || tokens.at(0).type()==tokenType::CONSTANT)) return tokens.at(0).number(xValue);
            if( tokens[0].category()==tokenCategory::LIST)
            {
                if(globals::userLists.contains(tokens[0].value())) return globals::userLists[tokens[0].value()];
                List list;
                if(globals::tempLists.contains(tokens[0].value()))
                {
                    globals::tempLists.cvisit(tokens[0].value(), [&](const auto& val){list=val.second;});
                    list.m_type=tokens[0].type();
                    // globals::tempLists.erase(tokens[0].value());
                    return list;
                }
            }

        }

        // if(globals::errorMessage=="" && !globals::passedCalculationsFile) globals::errorMessage+="Malformed expression\n";
        // globals::error=true;
    }
    return NAN;
}

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//                                                                    List Functions

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////


template <typename T> Token evaluateListFn( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams, tokenType type)
{
    std::vector<T> argVals;
    if(evaluateArgs(arg, xValue, argVals, fnCallParams)) return {"invalid",tokenType::INVALID};
    List list;
    list.m_type=type;
    list.m_values.reserve(argVals.size());
    for(const auto &val : argVals)
    {
        list.m_values.emplace_back(numToString(val));
    }
    auto name = std::format("\\{}",globals::tempLists.size());
    globals::tempLists.emplace(name,list);

    return {name, type};


}

template <typename T> Token evaluateForeach( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    std::vector<T> argVals;
    int nestingLevel{};
    std::string currentToken;
    std::string elementName;
    std::string expression;
    size_t offset{};
    auto newParams = fnCallParams;
    for(size_t i{}; i<arg.value().length() && nestingLevel>=0; i++)
    {

        updateNestingLevel(arg.value(), i, nestingLevel);
        if(nestingLevel<0) break;
        if(!(arg.value().at(i)==',' && nestingLevel==0) && i<arg.value().length()) currentToken.push_back(arg.value().at(i));
        else
        {
            if(elementName.empty())
            {
                if(isValidName(currentToken))
                {
                    elementName=currentToken;
                    currentToken.clear();
                }
            }
            else
            {
                expression=currentToken;
                offset=i+1;
                break;
            }
        }


    }
    if(evaluateArgs(Token(arg.value().substr(offset),tokenType::INVALID), xValue, argVals, fnCallParams)) return {"invalid",tokenType::INVALID};
    std::vector<std::string> list;
    list.reserve(argVals.size());
    for(const auto &val : argVals)
    {
        if(newParams.contains(elementName))
        {
            newParams[elementName]=numToString(val);
        }
        else newParams.emplace(elementName,numToString(val));
        auto res = calculation<T>(getTokens(expression,false,false,newParams), xValue,newParams);

        if(std::holds_alternative<T>(res))
        {
            list.emplace_back(numToString(std::get<T>(res)));
        }
        else list.emplace_back("nan");
    }
    auto name = std::format("\\{}",globals::tempLists.size());
    globals::tempLists.emplace(name,list);
    return {name,tokenType::LIST};
}

template <typename T> Token evaluateRepeat( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    std::vector<T> argVals;
    if(evaluateArgs(arg, xValue, argVals, fnCallParams)) return {"invalid",tokenType::INVALID};
    if(argVals.size()%2!=0) return {"invalid", tokenType::INVALID};
    std::vector<std::string> list;
    list.reserve(argVals.size());
    for(size_t i{}; i+1<argVals.size(); i+=2)
    {
        const auto &val = argVals[i];
        for(size_t j{}; j<argVals[i+1].real(); j++)
        {
            list.emplace_back(numToString(val));
        }
    }
    auto name = std::format("\\{}",globals::tempLists.size());
    globals::tempLists.emplace(name,list);
    return {name,tokenType::LIST};


}

template <typename T> Token evaluateSort( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    std::vector<T> argVals;
    if(evaluateArgs(arg, xValue, argVals, fnCallParams)) return {"invalid",tokenType::INVALID};
    std::sort(argVals.begin(),argVals.end(),[](const T& a, const T& b){return a.real()<b.real();});
    std::vector<std::string> list;
    list.reserve(argVals.size());
    for(const auto &val : argVals)
    {
        list.emplace_back(numToString(val));
    }
    auto name = std::format("\\{}",globals::tempLists.size());
    globals::tempLists.emplace(name,list);
    return {name,tokenType::LIST};
}

template <typename T> Token evaluateShuffle( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    std::vector<T> argVals;
    if(evaluateArgs(arg, xValue, argVals, fnCallParams)) return {"invalid",tokenType::INVALID};
    std::shuffle(argVals.begin(),argVals.end(),globals::randomMt);
    std::vector<std::string> list;
    list.reserve(argVals.size());
    for(const auto &val : argVals)
    {
        list.emplace_back(numToString(val));
    }
    auto name = std::format("\\{}",globals::tempLists.size());
    globals::tempLists.emplace(name,list);
    return {name,tokenType::LIST};
}

template <typename T> Token evaluateUnique( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    std::vector<T> argVals;
    if(evaluateArgs(arg, xValue, argVals, fnCallParams)) return {"invalid",tokenType::INVALID};

    // Bad and slow
    std::vector<T> unique{};
    if(argVals.size()>1)
    {
        unique.emplace_back(argVals[0]);
        for(size_t i{1}; i<argVals.size(); i++)
        {
            bool isDup{};
            for(size_t j{}; j<unique.size(); j++)
            {
                if(unique[j]==argVals[i]) isDup=true;
            }
            if(!isDup) unique.emplace_back(argVals[i]);
        }
    }
    std::vector<std::string> list;
    list.reserve(unique.size());
    for(const auto &val : unique)
    {
        list.emplace_back(numToString(val));
    }
    auto name = std::format("\\{}",globals::tempLists.size());
    globals::tempLists.emplace(name,list);
    return {name,tokenType::LIST};
}

template<typename T> [[nodiscard]]
std::variant<Token, T> evaluateAbs( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    auto res = calculation<T>(getTokens(arg.value()), xValue,fnCallParams);

    if(std::holds_alternative<T>(res))
    {
        return abs(std::get<T>(res));
    }
    else
    {
        List list = std::get<List>(res);
        switch(list.type())
        {
            case tokenType::LIST:
            {
                for(size_t i{}; i<list.m_values.size(); i++)
                {
                    auto &item = list.m_values[i];
                    T tmp = abs(list.get<T>(i));
                    item=numToString(tmp);
                }
                auto name = std::format("\\{}",globals::tempLists.size());
                globals::tempLists.emplace(name,list);
                return Token(name,list.type());
            }
            case tokenType::VECTOR:
            {
                T total;
                for(size_t i{}; i<list.m_values.size(); i++)
                {
                    // auto &item = list.m_values[i];
                    T tmp = pow(abs(list.get<T>(i)),2);
                    total+=tmp;
                }
                return sqrt(total);
            }
            default: return NAN;
        }
    }
}


///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//                                                                (Mostly) Number Functions

///////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
template <typename T>
void addArgVals(const std::string &currentToken, const T &xValue, std::vector<T>&argVals, const std::unordered_map<std::string, std::string> &fnCallParams, const size_t argsToEval)
{
    auto res = calculation<T>(getTokens(currentToken,false,false, fnCallParams), xValue, fnCallParams);
    if(std::holds_alternative<List>(res))
    {
        List list = std::get<List>(res);
        for(size_t i{}; i<list.m_values.size() && i<argsToEval; i++)
        {
            argVals.emplace_back(list.get<T>(i));
        }
    }
    else if(std::holds_alternative<T>(res))
    {
        argVals.emplace_back(std::get<T>(res));
    }
}

template <typename T> [[nodiscard]]
bool evaluateArgs( const Token &arg, const T &xValue, std::vector<T>&argVals, const std::unordered_map<std::string, std::string> &fnCallParams, size_t argsToEval)
{
    if(globals::error) return true;
    std::string currentToken;
    int nestingLevel{};
    std::string name;
    for(size_t i{}; i<arg.value().length() && nestingLevel>=0 && argVals.size()<argsToEval; i++)
    {
        if(globals::error) return true;

        updateNestingLevel(arg.value(), i, nestingLevel);
        if(nestingLevel<0) break;
        if(!(arg.value().at(i)==',' && nestingLevel==0) && i<arg.value().length()) currentToken.push_back(arg.value().at(i));
        else
        {
            if(!globals::userLists.contains(currentToken))
                addArgVals(currentToken, xValue, argVals, fnCallParams, argsToEval);
            else for(size_t i{}; i<globals::userLists[currentToken].m_values.size(); i++)
            {
                T num = globals::userLists[currentToken].get<T>(i);
                argVals.emplace_back(num);
            }
            currentToken.clear();
        }
    }
    if(!currentToken.empty())
    {
        if(!globals::userLists.contains(currentToken))
            addArgVals(currentToken, xValue, argVals, fnCallParams, argsToEval);
        else for(size_t i{}; i<globals::userLists[currentToken].m_values.size(); i++)
        {
            T num = globals::userLists[currentToken].get<T>(i);
            argVals.emplace_back(num);
        }
    }
    if(globals::error) return true;
    return false;
}

template <typename T>
T evaluateLength( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    std::vector<T> argVals;
    if(evaluateArgs(arg, xValue, argVals, fnCallParams)) return NAN;

    return argVals.size();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

inline char8_t hexDigitToDecimal(char c)
{
    if(c>='A' && c<='F') return c-'A'+10;
    else if(c>='0' && c<='9') return c-'0';
    else return -1;
}

template <typename T>
T evaluateFromHex( const Token &arg)
{
    std::string asHex = arg.value();
    if(asHex.length()<1) return NAN;
    if(asHex.starts_with("0x")) asHex.erase(0,2);
    if(asHex[asHex.length()-1]==')') asHex.pop_back();
    for(size_t i{}; i<asHex.length(); i++)
    {
        char c = asHex[i];
        if(c>='a' && c<='f')
        {
            asHex[i]=c-'a'+'A';
            c = asHex[i];
        }


        if(!(c>='0' && c<='9') && !(c>='A' && c<='F'))
        {
            for(size_t i{}; i<asHex.length(); i++)
            {
                char c = asHex[i];
                if(c>='a' && c<='f') asHex[i]=c-'a'+'A';
            }
            globals::errorMessage+="Bad input to fromHex(), ("+asHex+")\n";
            globals::error=true;
            return NAN;
        }
    }
    T result{};
    T factor{1};
    for(size_t i{asHex.length()-1}; i+1>0; i--)
    {
        result+=hexDigitToDecimal(asHex[i])*factor.real();
        factor.real(factor.real()*16);
    }

    return result;
}

template <typename T>
T evaluateFromBin( const Token &arg)
{
    std::string asBin = arg.value();
    if(asBin.length()<1) return NAN;
    if(asBin.starts_with("0b")) asBin.erase(0,2);
    if(asBin[asBin.length()-1]==')') asBin.pop_back();
    for (char c : asBin)
    {
        if(c!='0' && c!='1')
        {
            globals::errorMessage+="Bad input to fromBin(), ("+asBin+")\n";
            globals::error=true;
        }
    }
    T result{};
    T factor{1};
    for(size_t i{asBin.length()-1}; i+1>0; i--)
    {
        result+=(asBin[i]-'0')*factor.real();
        factor.real(factor.real()*2);
    }
    return result;
}

template <typename T>
T evaluateFromOct( const Token &arg)
{

    std::string asOct = arg.value();
    if(asOct.length()<1) return NAN;
    if(asOct[asOct.length()-1]==')') asOct.pop_back();
    for (char c : asOct)
    {
        if(!(c>='0' && c<='7'))
        {
            globals::errorMessage+="Bad input to fromOct(), ("+asOct+")\n";
            globals::error=true;
        }
    }
    T result{};
    T factor{1};
    for(size_t i{asOct.length()-1}; i+1>0; i--)
    {
        result+=(asOct[i]-'0')*factor.real();
        factor.real(factor.real()*8);
    }

    return result;
}

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

template <typename T> [[nodiscard]]
T evaluateSpline( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    std::vector<T> argVals;
    if(evaluateArgs(arg, xValue, argVals, fnCallParams)) return NAN;
    if(argVals.size()>0 && argVals[0].real()>=0)
    {
        // argvals[0] is used for what progress along a given spline to return.
        argVals[0].imag(0);
        auto splineNum = static_cast<size_t>(argVals[0].real())*3;
        const T prog=argVals[0]-T(floor(argVals[0].real()),floor(argVals[0].imag()));
        if(splineNum+4<argVals.size())
        {
            // Cubic Bézier curve.
            return pow(T(1, 0) - prog, 3) * argVals[splineNum + 1] + T(3, 0) * pow(T(1, 0) - prog, 2) * prog * argVals[splineNum + 2] +
                   T(3, 0) * (T(1, 0) - prog) * pow(prog, 2) * argVals[splineNum + 3] + pow(prog, 3) * argVals[splineNum + 4];
        }
    }
    return NAN;
}

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

template <typename T> [[nodiscard]]
T evaluateLerp( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    T result{};
    std::vector<T> argVals;
    if(evaluateArgs(arg, xValue, argVals, fnCallParams)) return NAN;
    if(argVals.size()>0 && argVals[0].real()>=0)
    {
        auto i = static_cast<size_t>(argVals[0].real());
        auto floorI = T(floor(argVals[0].real()),floor(argVals[0].imag()));
        auto ceilI = T(ceil(argVals[0].real()),ceil(argVals[0].imag()));
        if(floorI.real()==argVals[0] && i+1<argVals.size())
        {
            return argVals[i+1];
        }
        if(i+2<argVals.size())
        {
            return argVals[i+1]+(argVals[i+2]-argVals[i+1])*((argVals[0]-floorI))/(ceilI-floorI);
        }
    }
    return NAN;
}

//////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

template <typename T> [[nodiscard]]
T evaluateMean( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    T result{};
    std::vector<T> argVals;
    if(evaluateArgs(arg, xValue, argVals, fnCallParams)) return NAN;
    for(size_t i{}; i<argVals.size(); i++)
    {
        result+=argVals.at(i);
    }
    result=result/T(argVals.size());

    return result;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

template <typename T>
T evaluateMedian( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    if constexpr((std::is_same_v<T,cpp_complex<maxPrecision>> || std::is_same_v<T,graphNum>))
    {
        std::vector<T> argVals;
        if(evaluateArgs(arg, xValue, argVals, fnCallParams)) return NAN;

        std::sort(argVals.begin(), argVals.end(), [](const T& a, const T& b){return a.real()<b.real();});

        if(argVals.size()%2!=0) return argVals.at(argVals.size()/2);
        else return (argVals.at(argVals.size()/2-1)+argVals.at(argVals.size()/2))/T(2);
    }
    else return T();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

template <typename T>
T evaluateStdevp( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    if constexpr((std::is_same_v<T,cpp_complex<maxPrecision>> || std::is_same_v<T,graphNum>))
    {
        std::vector<T> argVals;
        if(evaluateArgs(arg, xValue, argVals, fnCallParams)) return NAN;

        std::sort(argVals.begin()+1, argVals.end(), [](const T& a, const T& b){return a.real()<b.real();});

        if(argVals.size()<2)
        {
            return T(0);
        }
        T summedIntermediates{};
        for(size_t i{}; i<argVals.size(); i++)
        {
            summedIntermediates+=argVals.at(i);
        }
        const T mean{summedIntermediates/T(argVals.size())};
        T summed{};
        for(size_t i{}; i<argVals.size(); i++)
        {
            summed+=pow(argVals.at(i)-mean,2);
        }


        return sqrt(summed/T(argVals.size())); // Intellegre
    }
    else return T();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

template <typename T> [[nodiscard]]
T evaluateLcm( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    // #error lcm infinite loops on table calculations
    if constexpr((std::is_same_v<T,cpp_complex<maxPrecision>> || std::is_same_v<T,graphNum>))
    {
        std::ostringstream numberAsOSStream;
        if constexpr(std::is_same_v<T,cpp_complex<maxPrecision>>)
        {
            numberAsOSStream.precision(maxPrecision);
        }
        else numberAsOSStream.precision(std::numeric_limits<graphNumType>::digits10);
        std::vector<T> argVals;
        T tempValue{};
        T numLeft{};
        T numRight{};

        if(evaluateArgs(arg, xValue, argVals, fnCallParams)) return NAN;
        for(size_t i{}; i<argVals.size(); i++)
        {
            argVals.at(i).imag(0);
        }
        if(globals::options.graph)
        {
            for(size_t i{}; i<argVals.size(); i++) argVals.at(i)=round(argVals.at(i).real());
        }
        for(size_t i{}; i<argVals.size(); i++)
        {
            if(argVals.at(i).real()<0) argVals.at(i).real(-argVals.at(i).real());
        }
        if(argVals.size()==1) return argVals.at(0);
        numLeft=argVals.at(0); //a
        numRight=argVals.at(1); //b
        while(argVals.at(1).real()!=0)
        {
            tempValue=argVals.at(1); //b
            argVals.at(1)=fmod(argVals.at(0).real(),argVals.at(1).real());
            argVals.at(0)=tempValue;
        }
        argVals.at(0)=(numLeft*numRight)/argVals.at(0);
        argVals.erase(argVals.begin()+1);
        if(argVals.size()>=2)
        {
            numberAsOSStream<<"lcm(";
            for(size_t i{}; i<argVals.size(); i++)
            {
                numberAsOSStream<<argVals.at(i).real();
                numberAsOSStream<<',';
            }
            Token newArg{numberAsOSStream.str(),tokenType::LCM};
            argVals.at(0)=evaluateLcm(newArg,xValue, fnCallParams);
        }
        return argVals.at(0);
    }
}

// ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

template <typename T> [[nodiscard]]
T evaluateGcf( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    if constexpr((std::is_same_v<T,cpp_complex<maxPrecision>> || std::is_same_v<T,graphNum>))
    {
        std::vector<T> argVals;
        T tempValue{};
        if(evaluateArgs(arg, xValue, argVals, fnCallParams)) return NAN;
        if(globals::options.graph)
        {
            for(size_t i{}; i<argVals.size(); i++)
            {
                argVals.at(i).imag(round(argVals.at(i).imag()));
                argVals.at(i).real(round(argVals.at(i).real()));
            }
        }
        for(size_t i{}; i<argVals.size(); i++)
        {
            if(argVals.at(i).real()<0) argVals.at(i).real(-argVals.at(i).real());
            if(argVals.at(i).imag()<0) argVals.at(i).imag(-argVals.at(i).imag());
        }
        while(argVals.size()>=2)
        {
            while(argVals.at(1).real()>0 || argVals.at(1).imag()>0)
            {
                tempValue=argVals.at(1);
                if(argVals.at(1).real()>0)
                    argVals.at(1).real(fmod(argVals.at(0).real(),argVals.at(1).real()));
                if(argVals.at(1).imag()>0)
                    argVals.at(1).imag(fmod(argVals.at(0).imag(),argVals.at(1).imag()));
                argVals.at(0)=tempValue;
            }
            argVals.erase(argVals.begin()+1);
        }
        return argVals.at(0);
    }
}

// ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

template <typename T=cpp_dec_float_100> [[nodiscard]]
T evaluateRndint( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    if constexpr((std::is_same_v<T,cpp_complex<maxPrecision>> || std::is_same_v<T,graphNum>))
    {
        std::vector<T> argVals;

        if(evaluateArgs(arg, xValue, argVals, fnCallParams,2)) return NAN;

        if(argVals.size()==1) return argVals.at(0).real();

        if(argVals.at(0).real()!=argVals.at(0).real() || argVals.at(1).real()!=argVals.at(1).real()) return NAN;

        if(argVals.at(0).real()>argVals.at(1).real()) std::swap(argVals.at(0), argVals.at(1));

        std::uniform_int_distribution<> intDist(static_cast<int>(argVals.at(0).real()),static_cast<int>(argVals.at(1).real()));
        return T(intDist(globals::randomMt),0);
    }
}

// ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

template <typename T> [[nodiscard]]
T evaluateRndsel( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    if constexpr((std::is_same_v<T,cpp_complex<maxPrecision>> || std::is_same_v<T,graphNum>))
    {
        std::vector<T> argVals;
        if(evaluateArgs(arg, xValue, argVals, fnCallParams)) return NAN;
        if(argVals.size()==0) return NAN;
        std::uniform_int_distribution<size_t> intDist(0, argVals.size()-1);
        return argVals.at(intDist(globals::randomMt));
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

template <typename T> [[nodiscard]]
T evaluateMax( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    std::vector<T> argVals;
    if(evaluateArgs(arg, xValue, argVals, fnCallParams)) return NAN;

    for(size_t i{}; i<argVals.size(); i++) if(argVals.at(i).imag()>argVals.at(0).imag()) argVals.at(0).imag(argVals.at(i).imag());
    for(size_t i{}; i<argVals.size(); i++) if(argVals.at(i).real()>argVals.at(0).real()) argVals.at(0).real(argVals.at(i).real());
    return argVals.at(0);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

template <typename T> [[nodiscard]]
T evaluateDiff( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    if constexpr((std::is_same_v<T,cpp_complex<maxPrecision>> || std::is_same_v<T,graphNum>))
    {
        std::vector<T> argVals;
        std::string currentToken;
        int nestingLevel{};
        T diffStepSize=static_cast<T>(globals::options.xStep);
        if(diffStepSize.real()<0.01) diffStepSize=0.01;
        for(size_t i{}; i<arg.value().length() && nestingLevel>=0 && argVals.size()<2; i++)
        {
            if(globals::error) return NAN;
            updateNestingLevel(arg.value(), i, nestingLevel);
            if(nestingLevel<0) break;
            if(!(arg.value().at(i)==',' && nestingLevel==0) && i<arg.value().length()) currentToken.push_back(arg.value().at(i));
            else
            {
                auto res1 = calculation<T>(getTokens(currentToken), xValue+diffStepSize, fnCallParams);
                auto res2 = calculation<T>(getTokens(currentToken), xValue-diffStepSize, fnCallParams);
                if(std::holds_alternative<T>(res1) && std::holds_alternative<T>(res2))
                {
                    argVals.emplace_back(std::get<T>(res1));
                    argVals.emplace_back(std::get<T>(res2));
                }
                else return NAN;
                currentToken.clear();
                break;
            }
        }
        if(!currentToken.empty())
        {
            auto res1 = calculation<T>(getTokens(currentToken), xValue+diffStepSize, fnCallParams);
            auto res2 = calculation<T>(getTokens(currentToken), xValue-diffStepSize, fnCallParams);
            if(std::holds_alternative<T>(res1) && std::holds_alternative<T>(res2))
            {
                argVals.emplace_back(std::get<T>(res1));
                argVals.emplace_back(std::get<T>(res2));
            }
            else return NAN;
            currentToken.clear();
        }
        return (argVals.at(0)-argVals.at(1))/(diffStepSize.real()*T(2));
    }
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

template <typename T> [[nodiscard]]
T evaluateMin( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    std::vector<T> argVals;
    if(evaluateArgs(arg, xValue, argVals, fnCallParams)) return NAN;

    for(size_t i{}; i<argVals.size(); i++) if(argVals.at(i).imag()<argVals.at(0).imag()) argVals.at(0).imag(argVals.at(i).imag());
    for(size_t i{}; i<argVals.size(); i++) if(argVals.at(i).real()<argVals.at(0).real()) argVals.at(0).real(argVals.at(i).real());
    return argVals.at(0);
}
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

template <typename T>
T evaluateInRange( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    std::vector<T> argVals;

    if(evaluateArgs(arg, xValue, argVals, fnCallParams,3)) return NAN;
    if(argVals.size()<3) return NAN;
    auto &min=argVals[0];
    auto &expr=argVals[1];
    auto &max=argVals[2];

    return min.real()<=expr.real() && expr.real()<=max.real();
}
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

template <typename T>
T evaluateMix( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    std::vector<T> argVals;

    if(evaluateArgs(arg, xValue, argVals, fnCallParams,3)) return NAN;

    else if(argVals.size()<3) return argVals.at(0);
    else if(argVals.at(2).real()>=1) return argVals.at(1);
    else if(argVals.at(2).real()<=0) return argVals.at(0);

    else return argVals.at(0)*(T(1,0)-argVals.at(2))+argVals.at(1)*argVals.at(2);
}

template <typename T> T evaluateAtan2( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    std::vector<T> argVals;
    if(evaluateArgs(arg, xValue, argVals, fnCallParams,2)) return NAN;

    if(argVals.size()<2) return NAN;

    return atan2(argVals.at(1).real(),argVals.at(0).real());

}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

template <typename T>
T evaluateSabs( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    std::vector<T> argVals;
    if(evaluateArgs(arg, xValue, argVals, fnCallParams,2)) return NAN;

    if(argVals.size()<2) argVals.emplace_back(0.1); // Default argument
    T enumerator=argVals.at(1)-abs(argVals.at(0));
    if(enumerator.real()<0) enumerator.real(0);
    return abs(argVals.at(0))+(pow(enumerator,2)/(T(2)*argVals.at(1)));
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

template<typename T> [[nodiscard]]
std::variant<Token, T> evaluateIf( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    if constexpr((std::is_same_v<T,cpp_complex<maxPrecision>> || std::is_same_v<T,graphNum>))
    {
        std::vector<T> argVals;
        std::string currentToken;
        std::vector<std::string> args;

        int nestingLevel{};
        for(size_t i{}; i<arg.value().length() && nestingLevel>=0 && argVals.size()<3; i++)
        {
            if(globals::error) return true;
            updateNestingLevel(arg.value(), i, nestingLevel);
            if(nestingLevel<0) break;
            if((arg.value().at(i)!=',' || nestingLevel!=0) && i<arg.value().length()) currentToken.push_back(arg.value().at(i));
            else
            {
                args.emplace_back(currentToken);
                currentToken.clear();
            }
        }
        if(!currentToken.empty())
        {
            args.emplace_back(currentToken);
        }
        if(args.size()<2) return NAN;
        auto res = calculation<T>(getTokens(args.at(0),false,false, fnCallParams), xValue,fnCallParams);


        if(std::get<T>(res).real())
        {
            auto res = calculation<T>(getTokens(args.at(1),false,false, fnCallParams), xValue, fnCallParams);
            if(std::holds_alternative<T>(res))
            {
                return std::get<T>(res);
            }
            else
            {
                List list = std::get<List>(res);
                auto name = std::format("\\{}",globals::tempLists.size());
                globals::tempLists.emplace(name,list);
                return Token(name,tokenType::LIST);
            }
        }
        else
        {
            if(args.size()>2)
            {
                auto res = calculation<T>(getTokens(args.at(2),false,false, fnCallParams), xValue, fnCallParams);
                if(std::holds_alternative<T>(res))
                {
                    return std::get<T>(res);
                }
                else
                {
                    List list = std::get<List>(res);
                    auto name = std::format("\\{}",globals::tempLists.size());
                    globals::tempLists.emplace(name,list);
                    return Token(name,tokenType::LIST);
                }
            }
            else return NAN;
        }
    }
    else return T();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

template <typename T>
T evaluateRound( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    std::vector<T> argVals;
    if(evaluateArgs(arg, xValue, argVals, fnCallParams,2)) return NAN;

    if(argVals.size()==1 || (argVals.at(1).real()<1 && argVals.at(1).imag()<1)) return T(round(argVals.at(0).real()),round(argVals.at(0).imag()));

    if(argVals.at(1).real()>maxPrecision) argVals.at(1).real(maxPrecision);
    else if(argVals.at(1).real()<0) argVals.at(1).real(0);

    if(argVals.at(1).imag()>maxPrecision) argVals.at(1).imag(maxPrecision);
    else if(argVals.at(1).imag()<0) argVals.at(1).imag(0);

    argVals.at(1)=T(floor(argVals.at(1).real()),floor(argVals.at(1).imag()));
    if(argVals.at(0).real()==argVals.at(0).real() && abs(argVals.at(0).real())!=INFINITY) argVals.at(0).real(argVals.at(0).real()-remainder(argVals.at(0).real(),1/pow(10,argVals.at(1).real())));
    if(argVals.at(0).imag()==argVals.at(0).imag() && abs(argVals.at(1).real())!=INFINITY) argVals.at(0).imag(argVals.at(0).imag()-remainder(argVals.at(0).imag(),1/pow(10,argVals.at(1).imag())));
    if(argVals.at(0).real()==-0) argVals.at(0).real(0);
    if(argVals.at(0).imag()==-0) argVals.at(0).imag(0);
    return argVals.at(0);

}
// ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

template <typename T>
T evaluateTrunc( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{

    std::vector<T> argVals;
    if(evaluateArgs(arg, xValue, argVals, fnCallParams,2)) return NAN;

    if(argVals.size()==1 || (argVals.at(1).real()<1 && argVals.at(1).imag()<1)) return T(trunc(argVals.at(0).real()),trunc(argVals.at(0).imag()));

    if(argVals.at(1).real()>maxPrecision) argVals.at(1).real(maxPrecision);
    else if(argVals.at(1).real()<0) argVals.at(1).real(0);

    if(argVals.at(1).imag()>maxPrecision) argVals.at(1).imag(maxPrecision);
    else if(argVals.at(1).imag()<0) argVals.at(1).imag(0);

    argVals.at(1)=T(floor(argVals.at(1).real()),floor(argVals.at(1).imag()));
    return argVals.at(0)-T(fmod(argVals.at(0).real(),1/pow(10,argVals.at(1).real())),fmod(argVals.at(0).imag(),1/pow(10,argVals.at(1).imag())));

    // return argVals.at(0)-fmod(argVals.at(0),1/pow(10,argVals.at(1)));
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

template <typename T>
T evaluateRoot( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    if constexpr((std::is_same_v<T,cpp_complex<maxPrecision>> || std::is_same_v<T,graphNum>))
    {
        std::vector<T> argVals;
        if(evaluateArgs(arg, xValue, argVals, fnCallParams,2)) return NAN;

        if(argVals.size()==1) return sqrt(argVals.at(0)); // Default: sqrt()

        return pow(argVals.at(0), T(1)/argVals.at(1));
    }
    else return T();
}

// ////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

template <typename T>
T evaluateLog( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    if constexpr((std::is_same_v<T,cpp_complex<maxPrecision>> || std::is_same_v<T,graphNum>))
    {
        std::vector<T> argVals;
        if(evaluateArgs(arg, xValue, argVals, fnCallParams,2)) return NAN;

        if(argVals.size()==1) argVals.emplace(argVals.begin(),10); // Default argument
        return log(argVals.at(1))/log(argVals.at(0));
    }
    else return T();
}


template<typename T> [[nodiscard]]
std::variant<Token, T> evaluateCustomFn( const Token &arg, const T &xValue, const std::unordered_map<std::string, std::string> &fnCallParams)
{
    if constexpr((std::is_same_v<T,cpp_complex<maxPrecision>> || std::is_same_v<T,graphNum>))
    {
        size_t offset{};
        for(size_t i{MAX_KEYWORD_LENGTH}; i>0; i--)
        {
            if(globals::userFunctions.find(arg.value().substr(0,i))!=globals::userFunctions.end())
            {
                offset=i;
                break;
            }
        }


        if(offset==0) return NAN;
        Function fn=globals::userFunctions.find(arg.value().substr(0,offset))->second;
        std::vector<T> argVals;
        if(offset<arg.value().length()-1)
        {
            Token argWithoutName{arg.value().substr(offset+1),tokenType::INVALID};
            if(evaluateArgs(argWithoutName, xValue, argVals, fnCallParams,fn.argc)) return NAN;
        }

        std::unordered_map<std::string,std::string> paramVariables{};

        std::ostringstream oss;
        for(size_t i{}; i<argVals.size() && i<fn.argNames.size(); i++)
        {
            std::string paramName=fn.argNames.at(i);
            for(size_t i{}; i<paramName.length(); i++)
            {
                char c=paramName.at(i);
                if(paramName.length()==1 && c=='x') break;
                if((c=='\t' || c=='\n' || c=='\\' || c=='(' || c==')' || c=='x') || c<=' ' || i>=MAX_KEYWORD_LENGTH)
                {
                    return NAN;
                }
            }

            oss.str("");
            if constexpr(std::is_same_v<T,graphNum>)
            {
                oss.precision(15);
            }
            else oss.precision(maxPrecision);

            oss<<argVals.at(i);
            if(paramVariables.find(paramName)!=paramVariables.end()) return NAN; // Bad definition, multiple params with same name
            else paramVariables.emplace(paramName, oss.str());

        }

        std::vector<Token> tokens=getTokens(globals::userFunctions.find(arg.value().substr(0,offset))->second.definition,false,true,paramVariables);
        if(argVals.size()>=fn.argc)
        {
            auto res = calculation<T>(tokens, xValue, paramVariables);
            if(std::holds_alternative<T>(res))
            {
                return std::get<T>(res);
            }
            else
            {
                List list = std::get<List>(res);
                auto name = std::format("\\{}",globals::tempLists.size());
                globals::tempLists.emplace(name,list);
                return Token(name,tokenType::LIST);
            }
        }
        else return NAN;

    }
    return NAN;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
using intType = int64_t;
template<typename T>
T evaluateBinary(Token &numberTokenLeft, Token &operation, Token &numberTokenRight, const T &xValue)
{

    if(globals::error) return NAN;
    T x{numberTokenLeft.number(xValue)};
    T y{numberTokenRight.number(xValue)};
    if(globals::opToID.find(operation.value())==globals::opToID.end()) return evaluateCustomBinary(numberTokenLeft, operation, numberTokenRight, xValue);
    using namespace globals;
    using enum idToOp;
    idToOp id=globals::opToID.find(operation.value())->second;

    #warning Remove all the .real() and .imag() where possible
    if constexpr((std::is_same_v<T,cpp_complex<maxPrecision>> || std::is_same_v<T,graphNum>))
        switch(id) // This goes against every principle.
        {
            case ADD: return x+y;
            case MULTIPLY: return x*y;
            case CROSS_PRODUCT: return x*y; // Should be the same as regular multiplication for two numbers
            case DIVIDE: return x/y;
            case FLOOR_DIV: return floor(x.real()/y.real());
            case EXPONENTIATE:
            {
                if(y!=floor(y.real()) || abs(y.real())>INT_MAX) return pow(x, y);
                else return pow(x,static_cast<int>(y.real()));
            }
            case MODULUS: return x-y*floor(x.real()/y.real());
            case LESS: return x.real()<y.real();
            case GREATER: return x.real()>y.real();
            case EQUALS: return x==y;
            case FMOD: return fmod(x.real(),y.real());
            case RMOD: return remainder(x.real(),y.real());
            case NPK:
            {
                if(x.real()>=y.real()) return (tgamma(x.real()+1)/tgamma(x.real()-y.real()+1));
                else return NAN;
            }
            case NCK:
            {
                if(x.real() >= y.real()) return (tgamma(x.real() + 1) / (tgamma(y.real())*tgamma(x.real() - y.real() + 1)));
                else return NAN;
            }

            case AND: return x.real()&&y.real();
            case XOR: return (!x.real())!=(!y.real());
            case AROUND: return abs(x-y)<=globals::options.aroundTruthinessLeniency.real();
            case OR: return x.real()||y.real();
            case NOT_EQ: return x!=y;
            case GREATER_EQ: return x.real()>=y.real();
            case LESS_EQ: return x.real()<=y.real();

            case SHIFT_LEFT:
            if(x.real()==x.real() && y.real()==y.real() && x.imag()==x.imag() && y.imag()==y.imag())
                return T(static_cast<intType>(x.real())<<static_cast<intType>(y.real()), static_cast<intType>(x.imag())<<static_cast<intType>(y.imag())); break;
            case SHIFT_RIGHT:
            if(x.real()==x.real() && y.real()==y.real() && x.imag()==x.imag() && y.imag()==y.imag())
                return T(static_cast<intType>(x.real())>>static_cast<intType>(y.real()), static_cast<intType>(x.imag())>>static_cast<intType>(y.imag())); break;
            case BITWISE_AND:
            if(x.real()==x.real() && y.real()==y.real() && x.imag()==x.imag() && y.imag()==y.imag())
                return T(static_cast<intType>(x.real())&static_cast<intType>(y.real()),static_cast<intType>(x.imag())&(static_cast<intType>(y.imag()))); break;
            case BITWISE_OR:
            if(x.real()==x.real() && y.real()==y.real() && x.imag()==x.imag() && y.imag()==y.imag())
                return T(static_cast<intType>(x.real())|static_cast<intType>(y.real()),static_cast<intType>(x.imag())|(static_cast<intType>(y.imag()))); break;

            case BITWISE_XOR:
            if(x.real()==x.real() && y.real()==y.real() && x.imag()==x.imag() && y.imag()==y.imag())
                return T(static_cast<intType>(x.real())^static_cast<intType>(y.real()),static_cast<intType>(x.imag())^(static_cast<intType>(y.imag()))); break;
            case SPACESHIP:
            {
                T result{};
                if(x.real()>y.real()) result.real(1);
                else if(x.real()==y.real()) result.real(0);
                else if(x.real()<y.real()) result.real(-1);
                else result.real(NAN);

                if(x.imag()>y.imag()) result.imag(1);
                else if(x.imag()==y.imag()) result.imag(0);
                else if(x.imag()<y.imag()) result.imag(-1);
                else result.imag(NAN);
                return result;
            }
            default: std::cerr<<"Declared, but undefined binary operator used... wonder how that happened.\n";
        }

    return NAN;
}


template<typename T>
std::variant<Token, T> evaluateBinaryList(Token &listLeft, Token &operation, Token &listRight, const T &xValue)
{

    if(globals::error) return {};
    List xs{getListFromToken(listLeft)};
    List ys{getListFromToken(listRight)};


    T y;
    T x;
    tokenType resultType{tokenType::LIST};

    if((listLeft.type()==tokenType::VECTOR && listRight.type() == tokenType::VECTOR) && globals::opToID.contains(operation.value()))
    {
        using namespace globals;
        idToOp id=globals::opToID.find(operation.value())->second;

        switch(id)
        {
            case MULTIPLY:
            {
                T total{};
                for(size_t i{}; i < xs.m_values.size() && i < ys.m_values.size(); i++)
                {
                    y = ys.get<T>(i);
                    x = xs.get<T>(i);
                    Token xTok{x};
                    Token yTok{y};
                    total+=evaluateBinary(xTok, operation, yTok, xValue);
                }
                return total;
            }
            case CROSS_PRODUCT:
            {
                if(ys.m_values.size()==3 && xs.m_values.size()==3)
                {
                    resultType=tokenType::VECTOR;
                    List res;
                    res.m_type=tokenType::VECTOR;
                    res.m_values.reserve(3);
                    T x1 = xs.get<T>(0);
                    T x2 = xs.get<T>(1);
                    T x3 = xs.get<T>(2);
                    T y1 = ys.get<T>(0);
                    T y2 = ys.get<T>(1);
                    T y3 = ys.get<T>(2);
                    res.m_values.emplace_back(numToString(x2*y3-x3*y2));
                    res.m_values.emplace_back(numToString(x3*y1-x1*y3));
                    res.m_values.emplace_back(numToString(x1*y2-x2*y1));
                    auto name = std::format("\\{}", globals::tempLists.size());
                    globals::tempLists.emplace(name, res);
                    return Token(name, resultType);
                }
            }
        }
    }
    List res;
    res.m_values.reserve(fmin(xs.m_values.size(), ys.m_values.size()));
    for(size_t i{}; i < xs.m_values.size() && i < ys.m_values.size(); i++)
    {
        // if((listLeft.type()==tokenType::VECTOR || listRight.type() == tokenType::VECTOR) &&
        //    ys.m_values.size()!=xs.m_values.size())
        // {
        //     if(globals::reportErrors)
        //     {
        //         globals::errorMessage+="Vectors must have equivalent"
        //     }
        //     return NAN;
        // }
        resultType=tokenType::LIST;
        y = ys.get<T>(i);
        x = xs.get<T>(i);
        Token xTok{x};
        Token yTok{y};
        res.m_values.emplace_back(numToString(evaluateBinary(xTok, operation, yTok, xValue)));
    }
    auto name = std::format("\\{}", globals::tempLists.size());
    globals::tempLists.emplace(name, res);
    return Token(name, resultType);
}

enum typeofReturn : uint8_t
{
    NUMBER,
    LIST,
    VECTOR,
};

template<typename T>
std::variant<Token, T> evaluateUnaryList(Token &listLeft, Token &operation, const T &xValue)
{
    if(globals::error) return {};
    if(globals::opToID.contains(operation.value()))
    {
        using namespace globals;
        using enum idToOp;
        idToOp id=globals::opToID.at(operation.value());
        if(id==TYPEOF)
            switch(listLeft.type())
            {
                case tokenType::LIST: return std::to_underlying(LIST);
                case tokenType::LIST_FN: return std::to_underlying(LIST);
                case tokenType::VECTOR: return std::to_underlying(VECTOR);
                case tokenType::VEC_FN: return std::to_underlying(VECTOR);
                default: return NAN;
            }
    }
    List xs{getListFromToken(listLeft)};

    List res;
    T x;
    res.m_values.reserve(xs.m_values.size());
    for(size_t i{}; i < xs.m_values.size(); i++)
    {
        x = xs.get<T>(i);
        Token xTok{x};
        res.m_values.emplace_back(numToString(evaluateUnary(xTok, operation, xValue)));
    }
    auto name = std::format("\\{}", globals::tempLists.size());
    globals::tempLists.emplace(name, res);
    return Token(name, listLeft.type());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
template<typename T>
T evaluateUnary(Token &numberToken, Token &operation, const T &xValue)
{
    if(globals::error) return NAN;
    if(globals::opToID.find(operation.value())==globals::opToID.end()) return evaluateCustomUnary(numberToken, operation, xValue);
    using namespace globals;
    using enum idToOp;
    idToOp id=globals::opToID.find(operation.value())->second;
    T x=numberToken.number(xValue);

    if constexpr((std::is_same_v<T,cpp_complex<maxPrecision>> || std::is_same_v<T,graphNum>)) // Jank
        switch(id) // :horror:
        {
            case NOT: return !x.real();
            case BITWISE_NOT: if(x.real()==x.real()) return ~static_cast<intType>(x.real());
            // case BITWISE_NOT: return T(~static_cast<intType>(x.real()),(~static_cast<intType>(x.imag())));
            case FACTORIAL:
            {
                return tgamma(x.real()+1);
            }
            case MINUS: return -x;
            case DOUBLE_FACTORIAL:
            {
                // This sucks but apparently the radix of cpp_complex<MAX_PRECISION>, based on cpp_bin_float_100, is 0, so the constant thingy complains if I don't do it this way.
                if constexpr(std::is_same_v<T,cpp_complex<maxPrecision>>)
                {
                    return pow(T(2)/cpp_complex<maxPrecision>(boost::math::constants::pi<cpp_bin_float_100>(),0.),T(1)/4.*(T(1)-cos(cpp_complex<maxPrecision>(boost::math::constants::pi<cpp_bin_float_100>(),0.)*x)))*pow(2,x/T(2))*tgamma(x.real()/2+1);
                }
                else return pow(T(2)/boost::math::constants::pi<graphNumType>(),T(1)/4.*(T(1)-cos(boost::math::constants::pi<graphNumType>()*x)))*pow(2,x/T(2))*tgamma(x.real()/2+1);
            }
            case SINC:
            {
                if(x.real()!=0) return sin(x)/x;
                else return 1;
            }
            case SINC_SQUARED:
            {
                if(x.real()!=0) return pow(sin(x)/x,2);
                else return 1;
            }
            case EXP:
            {
                Token e{tokenType::CONSTANT,"e"};
                return pow(e.number(xValue),x);
            }
            case SIGN:
            {
                if(x.real()>0) return 1;
                if(x.real()<0) return-1;
                else return 0;
            }
            case SQRT: return sqrt(x);
            case CBRT: return pow(x,1./3);
            case QTRT: return pow(x,0.25);


            case SIN: return sin(x);
            case COS: return cos(x);
            case TAN: return tan(x);

            case SINH: return sinh(x);
            case COSH: return cosh(x);
            case TANH: return tanh(x);


            case ASIN: return asin(x);
            case ACOS: return acos(x);
            case ATAN: return atan(x);

            case ASINH: return asinh(x);
            case ACOSH: return acosh(x);
            case ATANH: return atanh(x);


            case SEC: return T(1)/cos(x);
            case CSC: return T(1)/sin(x);
            case COT: return T(1)/tan(x);

            case SECH: return T(1)/cosh(x);
            case CSCH: return T(1)/sinh(x);
            case COTH: return T(1)/tanh(x);

            case ASEC: return acos(T(1)/x);
            case ACSC: return asin(T(1)/x);
            case ACOT: return atan(T(1)/x);

            case ASECH: return acosh(T(1)/x);
            case ACSCH: return asinh(T(1)/x); // aschhschhshuhuschush
            case ACOTH: return atanh(T(1)/x);

            case PRIME:
            {
                x=floor(x.real());
                if(x.real()<=1) return false;
                else if(x.real()==2 || x.real()==3) return true;
                else if(fmod(x.real(),2)==0 || fmod(x.real(),3)==0) return false;
                for(size_t i{5}; i*i<=x.real(); i+=6)
                {
                    if(fmod(x.real(),i)==0 || fmod(x.real(),i+2)==0) return false;
                }
                return true;
            }
            case LN: return log(x);
            case LN_SQUARED: return pow(log(x),2);
            case ABS: return abs(x);
            case FLOOR: return T(floor(x.real()),floor(x.imag()));
            case TRUNC: return T(trunc(x.real()),trunc(x.imag()));
            case CEIL: return T(ceil(x.real()),ceil(x.imag()));
            case BANKERS_ROUND:
            {
                if(x+0.5==round(x.real()) && fmod(floor(x.real()),2)==0)
                {
                    return floor(x.real());
                }
                else return round(x.real());
            }
            case ROUND: return round(x.real());
            case SAT: return (1+abs(x)-abs(x-T(1)))/2;
            case RELU: return (x+abs(x))/T(2);
            case GELU:
            {
                if constexpr(std::is_same_v<T,cpp_complex<maxPrecision>>)
                {
                    return .5*x*(T(1)+tanh(sqrt(T(2)/boost::math::constants::pi<cpp_bin_float_100>())*(x+T(.044715)*pow(x,3))));
                }
                else return .5*x*(T(1)+tanh(sqrt(2/boost::math::constants::pi<graphNumType>())*(x+T(.044715)*pow(x,3))));
            }
            case SSTEP:
            {
                if(x.real()>1) return 1;
                else if(x.real()<0) return 0;
                return pow(x,2)*(T(3)-T(2)*x);
            }
            case LGAMMA:
            {
                return lgamma(x.real());
            }
            case GAMMA:
            {
                return tgamma(x.real());
            }


            case SIN_SQUARED: return pow(sin(x),2);
            case COS_SQUARED: return pow(cos(x),2);
            case TAN_SQUARED: return pow(tan(x),2);

            case SINH_SQUARED: return pow(sinh(x),2);
            case COSH_SQUARED: return pow(cosh(x),2);
            case TANH_SQUARED: return pow(tanh(x),2);

            case ASIN_SQUARED: return pow(asin(x),2);
            case ACOS_SQUARED: return pow(acos(x),2);
            case ATAN_SQUARED: return pow(atan(x),2);

            case ASINH_SQUARED: return pow(asinh(x),2);
            case ACOSH_SQUARED: return pow(acosh(x),2);
            case ATANH_SQUARED: return pow(atanh(x),2);

            case SEC_SQUARED: return pow(T(1)/cos(x),2);
            case CSC_SQUARED: return pow(T(1)/sin(x),2);
            case COT_SQUARED: return pow(T(1)/tan(x),2);

            case SECH_SQUARED: return pow(T(1)/cosh(x),2);
            case CSCH_SQUARED: return pow(T(1)/sinh(x),2);
            case COTH_SQUARED: return pow(T(1)/tanh(x),2);

            case ASEC_SQUARED: return pow(acos(T(1)/x),2);
            case ACSC_SQUARED: return pow(asin(T(1)/x),2);
            case ACOT_SQUARED: return pow(atan(T(1)/x),2);

            case ASECH_SQUARED: return pow(acosh(T(1)/x),2);
            case ACSCH_SQUARED: return pow(asinh(T(1)/x),2);
            case ACOTH_SQUARED: return pow(atanh(T(1)/x),2);

            case REAL: return x.real();
            case IMAG: return x.imag();
            case ARG: return arg(x);
            case NORM: return norm(x);
            case CONJ: return conj(x);
            case PROJ: return proj(x);
            case CIS: return cos(x)+T(0,1)*sin(x);
            case CIS_SQUARED: return pow(cos(x)+T(0,1)*sin(x),2);
            case CAS: return sin(x)+cos(x);
            case CAS_SQUARED: return pow(sin(x)+cos(x),2);
            case SWAP: return T(x.imag(),x.real());
            case TYPEOF: return std::to_underlying(NUMBER);


            default: std::cout<<"Declared, but undefined unary operator used\n";
        }
    return T();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

// The GOAT
// Lost plot relevancy as of recent
inline bool isRealNumber(const std::string &input, bool disallowSpecials)
{
    if(input.empty()) return false;
    if(!disallowSpecials)
    {
        if(input=="inf") return true;
        if(input=="-inf") return true;
        if(input=="nan") return true;
        if(input=="-nan") return true;
    }
    if(input=="-") return false;
    if(input=="e") return false;

    for(size_t i{}; i<input.length(); i++) if((input.at(i)<'0' || input.at(i)>'9') &&
                                               input.at(i)!='e' &&
                                               input.at(i)!='.' &&
                                               input.at(i)!='+' &&
                                               input.at(i)!='-') return false;
    size_t dotCount{};
    size_t eCount{};
    size_t exponentLength{};
    bool seenMinus{};


    for(size_t i{}; i<input.length() && eCount<2; i++)
    {
        if(eCount) exponentLength++;
        if(exponentLength>9) return false; // Avoids a really pissy crash.
        if((seenMinus && input.at(i)=='-')||(i>0 && input.at(i)=='-' && input.at(i-1)!='e')) return false;
        if(input.at(0)=='-' && i==0 && input.length()>1)
        {
            seenMinus=true;
            continue;
        }
        if(input.at(i)=='e')
        {
            if(i+2<input.length() && (input.at(i+1)=='+' || input.at(i+1)=='-') && std::isdigit(input.at(i+2))) i+=2;
            eCount++;
        }
        if(input.at(i)=='.')
        {
            dotCount++;
            if(i==input.length()-1) return false;
            if(eCount)
            {
                if(!globals::reportErrors) globals::errorMessage+="Number \""+input+"\" can only have an integer exponent\n";
                globals::error=true;
                return false;
            }
            if(dotCount>1)
            {
                if(!globals::reportErrors) globals::errorMessage+="Number \""+input+"\" has multiple decimal points\n";
                globals::error=true;
                return false;
            }
        }

        if(!isNumberPart(input.at(i))) return false;
    }
    if(eCount>1) return false;
    return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

inline bool isNumberPart(const char input)
{
    return (input>='0' && input<='9') || input=='.' || input=='e';
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////


inline long long unguardedGcd(long long a, long long b)
{
    if(b==0) return a;
    else return unguardedGcd(b,a%b);
}

inline Frac decimalToFraction(cpp_complex<maxPrecision> numerator, size_t precision)
{
    const bool negative{numerator.real()<0};
    if(negative) numerator=-numerator;
    std::string fraction;
    std::string number;
    std::ostringstream asOSStream;
    asOSStream.precision(15);
    if constexpr (std::is_same<cpp_complex<maxPrecision>,cpp_complex<maxPrecision>>()) asOSStream.precision(precision);
    asOSStream<<numerator;
    number=asOSStream.str();
    cpp_complex<maxPrecision> denominator{1};

    while(numerator!=round(numerator.real()) && numerator==numerator)
    {
        numerator*=10;
        denominator*=10;
    }

    size_t length=number.substr(number.find('.')+1).length()-1;
    bool hasTriedTwice{};
    retry:
    std::string pattern=number.substr(number.find('.')+1,length/2.f);
    size_t occurences{};
    for(size_t i{number.find('.')+1}; i<number.length() && !pattern.empty() && length>=11; i++)
    {
        if(number.find(pattern,i)==i)
        {
            occurences++;
            i+=pattern.length()-1;
        }
    }
    if(occurences<=1 && length>=12 && !hasTriedTwice)
    {
        length-=1;
        hasTriedTwice=true;
        goto retry;
    }


    if(occurences>1)
    {
        numerator=static_cast<cpp_complex<maxPrecision>>(number.substr(0,number.find('.')));
        denominator=pow(10,pattern.length())-1;
        numerator=(numerator*denominator)+std::stoll(pattern);
    }
    long long numeratori=static_cast<long long>(numerator);
    long long denominatori=static_cast<long long>(denominator);
    long long gcd=unguardedGcd(numeratori,denominatori);


    numerator/=gcd;
    denominator/=gcd;

    if(negative) numerator=-numerator;

    return {static_cast<float>(numerator),static_cast<float>(denominator)};
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////


inline bool isValidName(std::string &name, bool modifyName)
{
    if(name.empty()) return false;
    if(std::isdigit(name[0]))
    {
        if(!modifyName) return false;
        name.erase(0,1);
    }
    bool allDigits{true};
    for(size_t i{}; i<name.length(); i++)
    {
        if(name[i]<0) return false;
        char c=name.at(i);
        if(!std::isdigit(c)) allDigits=false;
        if(globals::bannedNameChars.contains(c) || i>=MAX_KEYWORD_LENGTH)
        {
            if(!modifyName) return false;
            name.erase(i--,1);
        }
    }
    if(globals::symbols.find(name)!=globals::symbols.end() || name=="h*")
    {
        return false;
    }
    if(allDigits) return false;
    return true;
}


inline bool isEmptyEquation(std::string equation)
{
    equation=replaceUnicode(equation);
    for(size_t i{}; i<equation.length(); i++)
    {
        if(!(lessetB::isValidInput(equation.at(i)))) equation.erase(equation.begin()+i--);
    }
    return !equation.length(); // True if 0
}

inline void addSeparatorAroundDigitGroups(std::string &num, char decimalSymbol, const std::string &separator)
{
    if(num=="Not a Number" || num=="nan")
    {
        num = "nan";
        return;
    }
    if(num.find(decimalSymbol)==std::string::npos && num.find(',')==std::string::npos)
    {
        size_t j{};
        for(size_t i{num.length()-1}; i>0; i--)
        {
            if(i==1 && num.at(0)=='-') continue;
            if(j%3==2 && std::isdigit(num[i]))
            {
                num.insert(i,separator);
                if(i>2)
                    i-=separator.length()-1;
                else break;
            }
            j++;
        }
    }
    else if(num.at(0)!='(' || num.find(',')==std::string::npos)
    {
        {
            size_t j{};
            for(size_t i{num.find(decimalSymbol)-1}; i>0; i--)
            {
                if(i==1 && num.at(0)=='-') continue;
                if(j%3==2 && std::isdigit(num[i]))
                {
                    num.insert(i,separator);
                    if(i>2)
                        i-=separator.length()-1;
                    else break;
                }
                j++;
            }
        }
        {
            size_t j{1};
            for(size_t i{num.find(decimalSymbol)+1}; i<num.length(); i++)
            {
                if(num.find("e")<i) break;
                if(i==1 && num.at(0)=='-') continue;
                if(j%4==0 && std::isdigit(num[i]))
                {
                    num.insert(i,separator);
                    i+=separator.length()-1;
                }
                j++;
            }
        }
    }
    else
    {
        std::string result="(";
        for(size_t i{}; i<2; i++)
        {
            std::string curr;
            if(i==0) curr=num.substr(1,num.find(',')-1);
            else curr=num.substr(1);
            num.erase(0,num.find(','));
            if(curr.find("Not a Number")!=std::string::npos || curr.find("nan")!=std::string::npos)
            {
                result+="nan";
                if(i==0) result+=",";
                continue;
            }

            if(curr.find("inf")!=std::string::npos || curr.find("∞")!=std::string::npos)
            {
                result+="inf";
                if(i==0) result+=",";
                continue;
            }

            if(curr.find(decimalSymbol)==std::string::npos)
            {
                size_t j{};
                for(size_t i{curr.length()-1}; i>0; i--)
                {
                    if(i==1 && curr.at(0)=='-') continue;
                    if(j%3==2 && std::isdigit(num[i]))
                    {
                        curr.insert(i,separator);
                        if(i>3)
                            i-=separator.length()-1;
                        else break;
                    }
                    j++;
                }
            }
            else
            {
                {
                    size_t j{};
                    for(size_t i{curr.find(decimalSymbol)-1}; i>0; i--)
                    {
                        if(i==1 && curr.at(0)=='-') continue;
                        if(j%3==2 && std::isdigit(num[i]))
                        {
                            curr.insert(i,separator);
                            if(i>3)
                                i-=separator.length()-1;
                            else break;
                        }
                        j++;
                    }
                }
                {
                    size_t j{1};
                    for(size_t i{curr.find(decimalSymbol)+1}; i<curr.length() && curr.at(i)!=')'; i++)
                    {
                        if(curr.find("e")<i) break;
                        if(i==1 && curr.at(0)=='-') continue;
                        if(j%4==0 && std::isdigit(curr[i]))
                        {
                            curr.insert(i,separator);
                            i+=separator.length()-1;
                        }
                        j++;
                    }
                }
            }

            result+=curr;
            if(i==0) result+=",";
        }
        if(result.at(result.length()-1)!=')') result+=")";
        num=result;
    }
}

[[nodiscard]] inline std::string formatNumber(std::string result, const Options &options, bool noFractions, const bool noConstants, const int decimalPrecision)
{
    size_t leadingSpaces{};
    size_t trailingSpaces{};

    while(result.length()>0 && result[0]==' ')
    {
        leadingSpaces++;
        result.erase(0,1);
    }
    while(result.length()>0 && result[result.length()-1]==' ')
    {
        trailingSpaces++;
        result.pop_back();
    }

    if(result.length()<3)
    {
        if(globals::useDecimalComma && (result.find('.')!=std::string::npos || result.find(',')!=std::string::npos) && !globals::error)
        {
            for(size_t i{}; i<result.length(); i++) if(result.at(i)==',') result.at(i)=';';
            for(size_t i{}; i<result.length(); i++) if(result.at(i)=='.') result.at(i)=',';
        }
        return result;
    }
    std::ostringstream resultAsOSStream;
    resultAsOSStream<<result;
    bool isKnownConstant{};
    bool isFraction{};
    // Show results equal to a constant as that constant
    if(!noConstants && options.prettyPrinting && globals::valueToConstant.find(resultAsOSStream.str())!=globals::valueToConstant.end())
    {
        result=globals::valueToConstant.find(resultAsOSStream.str())->second;
        isKnownConstant=true;
    }
    if(result.at(0)=='-')
    {

        // -0.00 -> 0.00
        std::string trimmedSpaces=result;
        for(int i{}; i<trimmedSpaces.length() && i+1>0; i++)
        {
            if(std::isspace(trimmedSpaces.at(i))) trimmedSpaces.erase(i--,1);
        }
        if(options.prettyPrinting && isRealNumber(trimmedSpaces))
        {
            double asNum{};
            std::from_chars(result.c_str(),result.c_str()+result.length(),asNum);
            if(asNum==0) result.erase(0,1);
        }
        if(!noConstants && options.prettyPrinting && resultAsOSStream.str().length()>1 && globals::valueToConstant.find(resultAsOSStream.str().substr(1))!=globals::valueToConstant.end())
        {
            result=globals::valueToConstant.find(resultAsOSStream.str().substr(1))->second;
            result.insert(0,"-");
            isKnownConstant=true;
        }
    }

    // Check for fractions
    if( options.prettyPrinting && !noFractions &&
        isRealNumber(resultAsOSStream.str(),true) &&
        !isKnownConstant &&
        resultAsOSStream.str().find('e')==std::string::npos)
    {
        Frac frac=decimalToFraction(static_cast<cpp_complex<maxPrecision>>(resultAsOSStream.str()));

        std::string currentResult=resultAsOSStream.str();
        resultAsOSStream.str("");
        resultAsOSStream<<frac.numer<<'/'<<frac.denom;
        static_cast<cpp_complex<maxPrecision>>(currentResult).real();

        // Just try a couple times
        for(size_t i{10};
            (frac.numer==INFINITY || abs(std::get<cpp_complex<maxPrecision>>(calculation<cpp_complex<maxPrecision>>(getTokens(resultAsOSStream.str(),false,true), NAN))-static_cast<cpp_complex<maxPrecision>>(currentResult)).real()>=cpp_complex<maxPrecision>(0.000000000000000000000000000000001).real()) &&
            i<=20; i++)
        {
            frac=decimalToFraction(static_cast<cpp_complex<maxPrecision>>(currentResult),i);
            resultAsOSStream.str("");
            resultAsOSStream<<frac.numer<<'/'<<frac.denom;
        }

        if( frac.denom!=1 &&
            abs(frac.numer)!=INFINITY &&
            abs(std::get<cpp_complex<maxPrecision>>(calculation<cpp_complex<maxPrecision>>(getTokens(resultAsOSStream.str(),false,true), NAN))-static_cast<cpp_complex<maxPrecision>>(currentResult).real())<cpp_complex<maxPrecision>(0.000000000000000000000000000000001).real() )
        {
            isFraction=true;
            result=resultAsOSStream.str();
        }
    }

    // Round
    if(decimalPrecision != maxPrecision && !isKnownConstant && !isFraction)
    {
        std::ostringstream oss;
        oss.precision(maxPrecision);
        oss << evaluateRound<cpp_complex<maxPrecision>>(Token(std::string("round((" + result + "),(" +
                                                                            std::to_string(decimalPrecision) + ',' +
                                                                            std::to_string(decimalPrecision) + ')'),
                                                                tokenType::ROUND),
                                                        NAN, std::unordered_map<std::string, std::string>());
        resultAsOSStream.str("");
        result = oss.str();
    }
    if(!isKnownConstant && options.prettyPrinting && !isFraction && result.find('e')==std::string::npos)
    {
        addSeparatorAroundDigitGroups(result, '.', globals::separator);
    }
    if(globals::useDecimalComma && (result.find('.')!=std::string::npos || result.find(',')!=std::string::npos) && !globals::error)
    {
        for(size_t i{}; i<result.length(); i++) if(result.at(i)==',') result.at(i)=';';
        for(size_t i{}; i<result.length(); i++) if(result.at(i)=='.') result.at(i)=',';
    }
    for(size_t i{1}; i<1000 && i<result.length()-2 && result.length()>2; i++)
    {
        if(std::isdigit(result.at(i-1)) && result.at(i)=='e' && (result.at(i+1)=='-' || result.at(i+1)=='+') && std::isdigit(result.at(i+2)))
        {
            result.replace(i,(result.at(i+1)=='-')+2*(result.at(i+1)=='+'),"×10^");
            i+=sizeof("×10^")+result.at(i+1)=='-';
        }
    }
    if(leadingSpaces!=0)
    {
        std::string spaces;
        spaces.reserve(leadingSpaces);
        for(size_t i{}; i<leadingSpaces; i++)
        {
            spaces.push_back(' ');
        }
        result.insert(0, spaces);
        spaces.clear();
        for(size_t i{}; i<trailingSpaces; i++)
        {
            spaces.push_back(' ');
        }
        result.append(spaces);
    }
    return result;
}

template<typename T>
inline T sstepCmpl(T x)
{
    if(x.real()>1) return 1;
    else if(x.real()<0) return 0;
    return pow(x,2)*(T(3)-T(2)*x);
}

template<typename T>
inline T sstep(T x)
{
    if(x>1) return 1;
    else if(x<0) return 0;
    return pow(x,2)*(T(3)-T(2)*x);
}

template<typename T>
inline T normalize(T val, T max, T min)
{
    return(val-min)/(max-min);
}

template<typename T>
inline T round(T num, size_t digits)
{
    return num-remainder(num,1/pow(10,digits));
}

// Lowk this thing is super outdated
/*
3+(pi/root(2+4,10-2))-25x

3: Number                                              -> NUMBER
+: BinaryOp                                            -> OPERATOR
(pi/root(2+4,10-2)): SubExpr                           -> SUBEXPR
    pi: Constant (Will later be replaced by Number)    -> CONSTANT
    /: BinaryOp                                        -> OPERATOR
    root(2+4,10-2): Root                               -> SUBEXPR
        argVals:
            [0]
                2: Number                              -> NUMBER
                +: BinaryOp                            -> OPERATOR
                4: Number                              -> NUMBER
            [1]
                10: Number                             -> NUMBER
               -: UnaryOp (Will later be treated as +-)-> OPERATOR
                2: Number                              -> NUMBER
-:UnaryOp (Will later be treated as +-)                -> OPERATOR
25:Number                                              -> NUMBER
x:Variable (Will later be replaced by Number)          -> NUMBER

*/

}

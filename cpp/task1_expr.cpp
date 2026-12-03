#include "MyStack.hpp"
#include <cstdint>
#include <iostream>

int precedence(const string &op) {
    if (op == "u+" || op == "u-") {
        return 3;
    }
    if (op == "*") {
        return 2;
    }
    return (op == "+" || op == "-") ? 1 : 0;
}

int64_t evaluate(const string &expression) {
    constexpr int64_t limit = 2000000000;
    const string invalid = "некорректное выражение";
    MyStack values, operators;
    auto apply = [&] {
        const auto op = operators.pop();
        check(op != "(" && values.n > 0, invalid);
        const int64_t right = stoll(values.pop());
        int64_t result = right;
        if (op == "u-") {
            result = -right;
        } else if (op != "u+") {
            check(values.n > 0, invalid);
            const int64_t left = stoll(values.pop());
            if (op == "+") {
                result = left + right;
            } else if (op == "-") {
                result = left - right;
            } else {
                result = left * right;
            }
        }
        check(-limit <= result && result <= limit, "результат операции вне допустимого диапазона");
        values.push(to_string(result));
    };

    bool needValue = true;
    for (size_t i = 0; i < expression.size(); ++i) {
        const char token = expression[i];
        if (token == ' ' || token == '\t' || token == '\r' || token == '\n') {
            continue;
        }
        if (token >= '0' && token <= '9') {
            check(needValue, invalid);
            int64_t value = 0;
            do {
                value = value * 10 + expression[i++] - '0';
                check(value <= limit, "число вне допустимого диапазона");
            } while (i < expression.size() && expression[i] >= '0' && expression[i] <= '9');
            --i;
            values.push(to_string(value));
            needValue = false;
        } else if (token == '(' && needValue) {
            operators.push("(");
        } else if (token == ')' && !needValue) {
            while (operators.n && operators.peek() != "(") {
                apply();
            }
            check(operators.n > 0, invalid);
            operators.pop();
        } else if (needValue && (token == '+' || token == '-')) {
            operators.push(string("u") + token);
        } else if (!needValue && (token == '+' || token == '-' || token == '*')) {
            const string op(1, token);
            while (operators.n && precedence(operators.peek()) >= precedence(op)) {
                apply();
            }
            operators.push(op);
            needValue = true;
        } else {
            throw runtime_error(invalid);
        }
    }
    check(!needValue, invalid);
    while (operators.n) {
        apply();
    }
    check(values.n == 1, invalid);
    return stoll(values.pop());
}

int main(int argc, char** argv) {
    string expression;
    if (argc == 1) {
        cout << "Ввод: ";
        getline(cin, expression);
    } else {
        for (int i = 1; i < argc; ++i) {
            if (i > 1) expression += ' ';
            expression += argv[i];
        }
    }
    try {
        cout << evaluate(expression) << '\n';
    } catch (const exception& error) {
        cerr << "Ошибка: " << error.what() << '\n';
        return 1;
    }
}

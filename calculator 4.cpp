// calculator.cpp - Windows Standard Calculator clone with Qt, in ONE file
// (no Q_OBJECT, so no moc step is needed; save this file as UTF-8)
#include <QtWidgets>
#include <cctype>
#include <cstdlib>
#include <cmath>
#include <iomanip>
#include <map>
#include <sstream>
#include <string>
using namespace std;

// ================= PART 1: Operations =================
// Operation is abstract: the common interface of all operations.
class Operation {
public:
    virtual string symbol() const = 0;     // text of the button, also shown on the expression line
    virtual ~Operation() {}
};
class BinaryOperation : public Operation {  // works on two numbers
public:
    virtual double execute(double a, double b) = 0;
};
class UnaryOperation : public Operation {   // works on the current number alone
public:
    virtual double execute(double a) = 0;
};

// Binary operations
struct Add : BinaryOperation {
    double execute(double a, double b) override { return a + b; }
    string symbol() const override { return "+"; }
};
struct Subtract : BinaryOperation {
    double execute(double a, double b) override { return a - b; }
    string symbol() const override { return "−"; }
};
struct Multiply : BinaryOperation {
    double execute(double a, double b) override { return a * b; }
    string symbol() const override { return "×"; }
};
struct Divide : BinaryOperation {
    double execute(double a, double b) override {
        if (b == 0) throw "Cannot divide by zero";
        return a / b;
    }
    string symbol() const override { return "÷"; }
};

// Unary operations
struct Reciprocal : UnaryOperation {
    double execute(double a) override {
        if (a == 0) throw "Cannot divide by zero";
        return 1 / a;
    }
    string symbol() const override { return "1/x"; }
};
struct Square : UnaryOperation {
    double execute(double a) override { return a * a; }
    string symbol() const override { return "x²"; }
};
struct SquareRoot : UnaryOperation {
    double execute(double a) override {
        if (a < 0) throw "Invalid input";
        return sqrt(a);
    }
    string symbol() const override { return "√"; }
};
struct Negate : UnaryOperation {
    double execute(double a) override { return 0 - a; }   // 0 - a, so zero stays 0
    string symbol() const override { return "±"; }
};
struct Percent : UnaryOperation {
    double execute(double a) override { return a / 100; }
    string symbol() const override { return "%"; }
};

// ================= PART 2: Calculator engine (knows nothing about Qt or the window) =================
class Calculator {
    string display = "0", expression;        // the current value, and the small line above it ("5 + 3 ×")
    double previous = 0, memory = 0;         // previous operand, memory value
    BinaryOperation* pending = nullptr;      // the operator waiting for the second number
    bool newNumber = true;                   // true = the next digit starts a new number
    map<string, BinaryOperation*> binary;    // button text -> operation
    map<string, UnaryOperation*> unary;

    double current() { return atof(display.c_str()); }
    string format(double n) { ostringstream s; s << setprecision(12) << n; return s.str(); }

    void calculate() {                       // previous (operator) current
        double result = pending->execute(previous, current());   // may throw
        pending = nullptr;
        display = format(result);
        newNumber = true;
    }

    void handle(string key) {
        if (key.size() == 1 && isdigit(key[0])) {
            if (newNumber || display == "0") display = "";
            if (display.size() < 16) display += key;
            newNumber = false;
        } else if (key == ".") {
            if (newNumber) { display = "0"; newNumber = false; }
            if (display.find('.') == string::npos) display += ".";
        } else if (binary.count(key)) {
            if (pending && !newNumber) {             // chain: in "5 + 3 ×" the + is calculated now
                expression += " " + display;
                calculate();
            } else expression = display;
            previous = current(); pending = binary[key]; newNumber = true; expression += " " + key;
        } else if (key == "=") {
            if (!pending) return;
            expression += " " + display + " =";
            calculate();
        } else if (key == "⌫") {
            if (newNumber) return;
            display.pop_back();
            if (display == "" || display == "-") display = "0";
        } else if (key == "CE") { display = "0"; newNumber = true; }
        else if (key == "C")  { display = "0"; expression = ""; pending = nullptr; newNumber = true; }
        else if (key == "MC") memory = 0;
        else if (key == "MR") { display = format(memory); newNumber = true; }
        else if (key == "M+") { memory += current(); newNumber = true; }
        else if (key == "M-") { memory -= current(); newNumber = true; }
        else if (key == "MS") { memory = current(); newNumber = true; }
        else if (unary.count(key)) { display = format(unary[key]->execute(current())); newNumber = true; }
    }

public:
    Calculator() {
        BinaryOperation* b[] = { new Add, new Subtract, new Multiply, new Divide };
        UnaryOperation* u[] = { new Reciprocal, new Square, new SquareRoot, new Negate, new Percent };
        for (BinaryOperation* op : b) binary[op->symbol()] = op;
        for (UnaryOperation* op : u) unary[op->symbol()] = op;
    }

    string getDisplay() { return display; }
    string getExpression() { return expression; }
    string getMemory() { return format(memory); }

    // The buttons and the keyboard both call this with a button text
    void press(string key) {
        try { handle(key); }
        catch (const char* error) {              // division by zero, invalid input
            display = error; expression = ""; pending = nullptr; newNumber = true;
        }
    }
};

// ================= PART 3: Keyboard handler =================
// Turns a key press into the text of the matching button ("" = key not used).
struct KeyboardHandler {
    static string translate(QKeyEvent* e) {
        switch (e->key()) {
            case Qt::Key_Return: case Qt::Key_Enter: case Qt::Key_Equal: return "=";
            case Qt::Key_Backspace: return "⌫";
            case Qt::Key_Delete:    return "CE";
            case Qt::Key_Escape:    return "C";
            case Qt::Key_Asterisk:  return "×";
            case Qt::Key_Slash:     return "÷";
            case Qt::Key_Minus:     return "−";
        }
        string text = e->text().toStdString();
        return string("0123456789.+%").find(text) != string::npos ? text : "";
    }
};

// ================= PART 4: The window =================
// Memory row first, then the 6x4 grid (same layout as the Windows Standard Calculator)
const char* labels[30] = {
    "MC", "MR", "M+", "M-", "MS", "M",
    "%",   "CE",  "C",  "⌫",
    "1/x", "x²",  "√",  "÷",
    "7",   "8",   "9",  "×",
    "4",   "5",   "6",  "−",
    "1",   "2",   "3",  "+",
    "±",   "0",   ".",  "="};

class CalculatorGUI : public QWidget {
    Calculator calc;
    QLabel *expression = new QLabel, *result = new QLabel("0");

    void press(string key) {
        if (key == "M") QMessageBox::information(this, "Memory", "Memory: " + QString::fromStdString(calc.getMemory()));
        else calc.press(key);
        expression->setText(QString::fromStdString(calc.getExpression()));
        result->setText(QString::fromStdString(calc.getDisplay()));
    }
    void keyPressEvent(QKeyEvent* event) override { press(KeyboardHandler::translate(event)); }

public:
    CalculatorGUI() {
        setWindowTitle("Calculator");
        setStyleSheet("QPushButton { font-size: 16px; min-height: 40px; }");
        QLabel* title = new QLabel("Standard");
        title->setStyleSheet("font-size: 16px; font-weight: bold;");
        expression->setAlignment(Qt::AlignRight);
        result->setAlignment(Qt::AlignRight);
        result->setStyleSheet("font-size: 36px;");

        QGridLayout* grid = new QGridLayout(this);     // 12 columns: memory button = 2, grid button = 3
        grid->addWidget(title, 0, 0, 1, 12);
        grid->addWidget(expression, 1, 0, 1, 12);
        grid->addWidget(result, 2, 0, 1, 12);
        for (int i = 0; i < 30; i++) {
            string key = labels[i];
            QPushButton* button = new QPushButton(QString::fromUtf8(labels[i]));
            button->setFocusPolicy(Qt::NoFocus);       // so the keyboard keeps working
            if (key == "=") button->setStyleSheet("background: #0067c0; color: white;");
            if (i < 6) grid->addWidget(button, 3, i * 2, 1, 2);
            else grid->addWidget(button, 4 + (i - 6) / 4, (i - 6) % 4 * 3, 1, 3);
            connect(button, &QPushButton::clicked, [this, key] { press(key); });
        }
    }
};

// ================= Main: application entry point =================
int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    CalculatorGUI window;
    window.resize(320, 460);
    window.show();
    return app.exec();
}

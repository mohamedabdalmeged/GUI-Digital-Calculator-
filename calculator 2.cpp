// calculator.cpp - Calculator with Qt, in ONE file (no Q_OBJECT, so no moc step is needed)
#include <QtWidgets>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <iomanip>
#include <map>
#include <sstream>
#include <string>
using namespace std;

// ============ PART 1: Operations (one abstract class, one small class per operation) ============
struct Operation { virtual double execute(double a, double b) = 0; virtual ~Operation() {} };

// Two numbers: a op b
struct Add      : Operation { double execute(double a, double b) override { return a + b; } };
struct Subtract : Operation { double execute(double a, double b) override { return a - b; } };
struct Multiply : Operation { double execute(double a, double b) override { return a * b; } };
struct Divide   : Operation { double execute(double a, double b) override { if (b == 0) throw "Cannot divide by zero"; return a / b; } };

// One number: only a is used (Percent also uses b = the previous number, so 200 + 10% = 20)
struct Reciprocal : Operation { double execute(double a, double) override { if (a == 0) throw "Cannot divide by zero"; return 1 / a; } };
struct Square     : Operation { double execute(double a, double) override { return a * a; } };
struct SquareRoot : Operation { double execute(double a, double) override { if (a < 0) throw "Invalid input"; return sqrt(a); } };
struct Negate     : Operation { double execute(double a, double) override { return 0 - a; } };
struct Percent    : Operation { double execute(double a, double b) override { return a * b / 100; } };

// ============ PART 2: Calculator engine (knows nothing about Qt or the window) ============
class Calculator {
    string display = "0", expression;   // the big number, and the small line above it ("5 + 3 x")
    double previous = 0, memory = 0;
    Operation* pending = nullptr;       // the operator waiting for the second number
    bool newNumber = true;              // true = the next digit starts a new number
    map<string, Operation*> ops = {
        {"+", new Add}, {"-", new Subtract}, {"x", new Multiply}, {"/", new Divide},
        {"1/x", new Reciprocal}, {"x^2", new Square}, {"sqrt", new SquareRoot}, {"+/-", new Negate}, {"%", new Percent}};

    double current() { return atof(display.c_str()); }
    string format(double n) { ostringstream s; s << setprecision(12) << n; return s.str(); }

    // Shows the result of an operation. On an error it shows the error text and returns false.
    bool run(Operation* op, double a, double b) {
        newNumber = true;
        try { display = format(op->execute(a, b)); return true; }
        catch (const char* error) { display = error; expression = ""; pending = nullptr; return false; }
    }
    // Calculates the waiting operation: previous (operator) current
    bool finish() { Operation* op = pending; pending = nullptr; return run(op, previous, current()); }

public:
    string getDisplay() { return display; }
    string getExpression() { return expression; }

    // The buttons and the keyboard both call this with a button label
    void press(string key) {
        if (key.size() == 1 && isdigit(key[0])) {
            if (newNumber || display == "0") display = "";
            if (display.size() < 16) display += key;
            newNumber = false;
        } else if (key == ".") {
            if (newNumber) { display = "0"; newNumber = false; }
            if (display.find('.') == string::npos) display += ".";
        } else if (key == "+" || key == "-" || key == "x" || key == "/") {
            if (pending && !newNumber) {                 // chain: in "5 + 3 x" the + is calculated now
                expression += " " + display;
                if (!finish()) return;
            } else expression = display;
            previous = current(); pending = ops[key]; newNumber = true; expression += " " + key;
        } else if (key == "=") {
            if (!pending) return;
            expression += " " + display + " =";
            finish();
        } else if (key == "<-") {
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
        else if (key == "M")  expression = "Memory: " + format(memory);
        else if (ops.count(key)) run(ops[key], current(), pending ? previous : 0);   // 1/x, x^2, sqrt, +/-, %
    }
};

// ============ PART 3: Keyboard handler (key press -> button label, "" = ignore) ============
struct KeyboardHandler {
    static string translate(QKeyEvent* e) {
        switch (e->key()) {
            case Qt::Key_Return: case Qt::Key_Enter: case Qt::Key_Equal: return "=";
            case Qt::Key_Backspace: return "<-";
            case Qt::Key_Delete:    return "CE";
            case Qt::Key_Escape:    return "C";
            case Qt::Key_Asterisk:  return "x";
        }
        string text = e->text().toStdString();
        return string("0123456789.+-/%").find(text) != string::npos ? text : "";
    }
};

// ============ PART 4: The window ============
// Memory row first, then the 6x4 grid
const char* labels[30] = {
    "MC", "MR", "M+", "M-", "MS", "M",
    "%",   "CE",   "C",    "<-",
    "1/x", "x^2",  "sqrt", "/",
    "7",   "8",    "9",    "x",
    "4",   "5",    "6",    "-",
    "1",   "2",    "3",    "+",
    "+/-", "0",    ".",    "="};

class CalculatorWindow : public QWidget {
    Calculator calc;
    QLabel *expression = new QLabel, *result = new QLabel("0");

    void press(string key) {
        calc.press(key);
        expression->setText(QString::fromStdString(calc.getExpression()));
        result->setText(QString::fromStdString(calc.getDisplay()));
    }
    void keyPressEvent(QKeyEvent* event) override { press(KeyboardHandler::translate(event)); }

public:
    CalculatorWindow() {
        setStyleSheet("QPushButton { font-size: 16px; min-height: 40px; }");
        expression->setAlignment(Qt::AlignRight);
        result->setAlignment(Qt::AlignRight);
        result->setStyleSheet("font-size: 36px;");

        QGridLayout* grid = new QGridLayout(this);     // 12 columns: memory button = 2, grid button = 3
        grid->addWidget(expression, 0, 0, 1, 12);
        grid->addWidget(result, 1, 0, 1, 12);
        for (int i = 0; i < 30; i++) {
            string key = labels[i];
            QPushButton* button = new QPushButton(labels[i]);
            button->setFocusPolicy(Qt::NoFocus);       // so the keyboard keeps working
            if (key == "=") button->setStyleSheet("background: #0067c0; color: white;");
            if (i < 6) grid->addWidget(button, 2, i * 2, 1, 2);
            else grid->addWidget(button, 3 + (i - 6) / 4, (i - 6) % 4 * 3, 1, 3);
            connect(button, &QPushButton::clicked, [this, key] { press(key); });
        }
    }
};

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    CalculatorWindow window;
    window.resize(320, 430);
    window.show();
    return app.exec();
}

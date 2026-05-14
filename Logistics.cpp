#define _CRT_SECURE_NO_WARNINGS
#include <iostream>
#include <string>
#include <set>
#include <unordered_set>
#include <functional>
#include <memory>
#include <vector>
#include <map>
#include <algorithm>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <ctime>
#include <random>
#include <limits>
#define NOMINMAX
#include <windows.h>
using namespace std;

// ============================================================
//  ЦЕНТРАЛІЗОВАНИЙ РЕЄСТР (std::set)
//  Валідує унікальність усіх ID у системі.
// ============================================================
class Registry {
private:
    set<string> ids;
    string registryName;
public:
    Registry(string name) : registryName(name) {}

    // Повертає true якщо ID успішно зареєстровано (немає дубліката)
    bool registerID(const string& id) {
        auto [it, inserted] = ids.insert(id);
        if (!inserted) {
            cout << "\n[!] ПОМИЛКА ЦІЛІСНОСТІ ДАНИХ: " << registryName
                << " з ID \"" << id << "\" вже існує в реєстрі!\n";
        }
        return inserted;
    }

    bool contains(const string& id) const {
        return ids.count(id) > 0;
    }

    void remove(const string& id) {
        ids.erase(id);
    }

    const set<string>& getAll() const { return ids; }
};

// Глобальні реєстри
Registry userRegistry("Користувач");
Registry deliveryRegistry("Доставка");
Registry transportRegistry("Транспортний засіб");

// ============================================================
//  ГЕНЕРАТОР УНІКАЛЬНИХ ID
// ============================================================
string generateID(const string& prefix) {
    static mt19937 rng(static_cast<unsigned>(time(nullptr)));
    uniform_int_distribution<int> dist(1000, 9999);
    return prefix + "-" + to_string(dist(rng));
}

// ============================================================
//  КЛАС КОРИСТУВАЧА
// ============================================================
class User {
private:
    string login;
    string name;
    string role; // ADMIN, LOGIST, GUEST
public:
    User(string login, string name, string role)
        : login(login), name(name), role(role) {}

    string getRole()  const { return role; }
    string getName()  const { return name; }
    string getLogin() const { return login; }

    bool isAdmin()  const { return role == "ADMIN"; }
    bool isLogist() const { return role == "LOGIST" || role == "ADMIN"; }
};

// ============================================================
//  АВТОРИЗАЦІЯ: завантаження з файлу
// ============================================================
struct UserRecord {
    string login, password, role;
};

vector<UserRecord> loadUsers(const string& filename) {
    vector<UserRecord> users;
    ifstream f(filename);
    if (!f.is_open()) {
        cout << "[!] Не вдалося відкрити " << filename << ". Використовуються дані за замовчуванням.\n";
        users.push_back({ "admin", "password123", "ADMIN" });
        users.push_back({ "logist1", "log2024", "LOGIST" });
        users.push_back({ "guest", "viewer", "GUEST" });
        return users;
    }
    string line;
    set<string> seenLogins;
    while (getline(f, line)) {
        if (line.empty() || line[0] == '#') continue;
        istringstream ss(line);
        UserRecord rec;
        ss >> rec.login >> rec.password >> rec.role;
        if (rec.login.empty()) continue;
        // Перевірка дублікатів через std::set
        if (!seenLogins.insert(rec.login).second) {
            cout << "[!] ПОМИЛКА ЦІЛІСНОСТІ: дублікат логіну \"" << rec.login
                << "\" у файлі користувачів. Запис проігноровано.\n";
            continue;
        }
        if (!userRegistry.registerID(rec.login)) continue;
        users.push_back(rec);
    }
    return users;
}

unique_ptr<User> authenticate(const vector<UserRecord>& users) {
    string login, password;
    cout << "\n  Логін: "; cin >> login;
    cout << "  Пароль: "; cin >> password;
    for (auto& rec : users) {
        if (rec.login == login && rec.password == password) {
            return make_unique<User>(login, login, rec.role);
        }
    }
    return nullptr;
}

// ============================================================
//  FORWARD DECLARATIONS для Visitor
// ============================================================
class ElectronicsCargo;
class FoodCargo;
class FragileCargo;

// ============================================================
//  VISITOR PATTERN
// ============================================================
class IVisitor {
public:
    virtual ~IVisitor() = default;
    virtual void visit(ElectronicsCargo& e) = 0;
    virtual void visit(FoodCargo& f) = 0;
    virtual void visit(FragileCargo& fr) = 0;
};

// ============================================================
//  FLYWEIGHT: базовий тип вантажу
// ============================================================
class CargoType {
protected:
    string categoryName;
    string iconData;
public:
    CargoType(string name, string icon) : categoryName(name), iconData(icon) {}
    virtual ~CargoType() = default;
    virtual void render(double weight, const string& trackingID) const = 0;
    virtual void accept(IVisitor& visitor) = 0;
    string getName() const { return categoryName; }
};

// --- Конкретні типи, сумісні з Visitor ---

class ElectronicsCargo : public CargoType {
    string brand, model;
public:
    ElectronicsCargo(string name, string icon, string b, string m)
        : CargoType(name, icon), brand(b), model(m) {}
    void render(double weight, const string& id) const override {
        cout << "   [Електроніка] " << brand << " " << model
            << " | ID: " << id << " | " << weight << " кг\n";
    }
    void accept(IVisitor& v) override { v.visit(*this); }
    string getBrand() const { return brand; }
    string getModel() const { return model; }
};

class FoodCargo : public CargoType {
    string expirationDate;
    bool isPerishable;
public:
    FoodCargo(string name, string icon, string exp, bool per)
        : CargoType(name, icon), expirationDate(exp), isPerishable(per) {}
    void render(double weight, const string& id) const override {
        cout << "   [Продукти] Термін придатності: " << expirationDate
            << " | ID: " << id << " | " << weight << " кг\n";
    }
    void accept(IVisitor& v) override { v.visit(*this); }
    string getExpirationDate() const { return expirationDate; }
    bool getPerishable() const { return isPerishable; }
};

class FragileCargo : public CargoType {
    double maxPressure;
public:
    FragileCargo(string name, string icon, double pressure)
        : CargoType(name, icon), maxPressure(pressure) {}
    void render(double weight, const string& id) const override {
        cout << "   [Крихкий вантаж] Макс. тиск: " << maxPressure
            << " кПа | ID: " << id << " | " << weight << " кг\n";
    }
    void accept(IVisitor& v) override { v.visit(*this); }
    double getMaxPressure() const { return maxPressure; }
};

// ============================================================
//  CONCRETE VISITORS
// ============================================================
class PriceOptimizationVisitor : public IVisitor {
    double weight;
    double ratePerKg; // базова ставка за кілограм
public:
    PriceOptimizationVisitor(double w, double rate) : weight(w), ratePerKg(rate) {}

    void visit(ElectronicsCargo& e) override {
        double basePrice = weight * ratePerKg;
        double surcharge = basePrice * 0.10;
        cout << "   >> Тип: Електроніка (" << e.getBrand() << " " << e.getModel() << ")\n";
        cout << "   >> Вага: " << weight << " кг | Ставка: " << fixed << setprecision(2) << ratePerKg << " USD/кг\n";
        cout << "   >> Базова ціна: " << basePrice << " USD\n";
        cout << "   >> Страхування +10%: +" << surcharge << " USD\n";
        cout << "   >> Підсумок: " << (basePrice + surcharge) << " USD\n";
    }
    void visit(FoodCargo& f) override {
        double basePrice = weight * ratePerKg;
        cout << "   >> Тип: Продукти (термін до " << f.getExpirationDate() << ")\n";
        cout << "   >> Вага: " << weight << " кг | Ставка: " << fixed << setprecision(2) << ratePerKg << " USD/кг\n";
        cout << "   >> Базова ціна: " << basePrice << " USD\n";
        if (f.getPerishable()) {
            double surcharge = basePrice * 0.20;
            cout << "   >> Доплата за експрес швидкопсувних +20%: +" << surcharge << " USD\n";
            cout << "   >> Підсумок: " << (basePrice + surcharge) << " USD\n";
        }
        else {
            cout << "   >> Стандартний тариф, без доплат.\n";
            cout << "   >> Підсумок: " << basePrice << " USD\n";
        }
    }
    void visit(FragileCargo& fr) override {
        double basePrice = weight * ratePerKg;
        double surcharge = basePrice * 0.15;
        cout << "   >> Тип: Крихкий вантаж (макс. тиск: " << fr.getMaxPressure() << " кПа)\n";
        cout << "   >> Вага: " << weight << " кг | Ставка: " << fixed << setprecision(2) << ratePerKg << " USD/кг\n";
        cout << "   >> Базова ціна: " << basePrice << " USD\n";
        cout << "   >> Спеціальне пакування +15%: +" << surcharge << " USD\n";
        cout << "   >> Підсумок: " << (basePrice + surcharge) << " USD\n";
    }
};

class JsonExportVisitor : public IVisitor {
public:
    void visit(ElectronicsCargo& e) override {
        cout << "   { \"type\": \"electronics\", \"brand\": \"" << e.getBrand()
            << "\", \"model\": \"" << e.getModel() << "\" }\n";
    }
    void visit(FoodCargo& f) override {
        cout << "   { \"type\": \"food\", \"expiration\": \"" << f.getExpirationDate()
            << "\", \"perishable\": " << (f.getPerishable() ? "true" : "false") << " }\n";
    }
    void visit(FragileCargo& fr) override {
        cout << "   { \"type\": \"fragile\", \"max_pressure\": " << fr.getMaxPressure() << " }\n";
    }
};

// ============================================================
//  FLYWEIGHT FACTORY
// ============================================================
class CargoFactory {
    map<string, shared_ptr<CargoType>> cache;
public:
    // Повертає або створює об'єкт типу вантажу (кешування)
    shared_ptr<CargoType> getElectronics(const string& brand, const string& model) {
        string key = "elec_" + brand + "_" + model;
        if (!cache.count(key)) {
            cache[key] = make_shared<ElectronicsCargo>("Електроніка", "ELEC_ICON", brand, model);
            cout << "   [Фабрика] Новий тип вантажу: Електроніка " << brand << " " << model << "\n";
        }
        else {
            cout << "   [Фабрика] Повторне використання типу: Електроніка " << brand << " " << model << "\n";
        }
        return cache[key];
    }
    shared_ptr<CargoType> getFood(const string& expDate, bool perishable) {
        string key = "food_" + expDate;
        if (!cache.count(key)) {
            cache[key] = make_shared<FoodCargo>("Продукти", "FOOD_ICON", expDate, perishable);
            cout << "   [Фабрика] Новий тип вантажу: Продукти (до " << expDate << ")\n";
        }
        else {
            cout << "   [Фабрика] Повторне використання типу: Продукти\n";
        }
        return cache[key];
    }
    shared_ptr<CargoType> getFragile(double pressure) {
        string key = "fragile_" + to_string((int)pressure);
        if (!cache.count(key)) {
            cache[key] = make_shared<FragileCargo>("Крихкий", "FRAG_ICON", pressure);
            cout << "   [Фабрика] Новий тип вантажу: Крихкий (тиск " << pressure << " кПа)\n";
        }
        else {
            cout << "   [Фабрика] Повторне використання типу: Крихкий\n";
        }
        return cache[key];
    }
    int getCacheSize() const { return (int)cache.size(); }
};

// ============================================================
//  OBSERVER PATTERN
// ============================================================
class IDeliveryObserver {
public:
    virtual ~IDeliveryObserver() = default;
    virtual void update(const string& message, const string& unitID) = 0;
};

class DeliverySubject {
    vector<shared_ptr<IDeliveryObserver>> observers;
public:
    void attach(shared_ptr<IDeliveryObserver> obs) { observers.push_back(obs); }
    void detach(shared_ptr<IDeliveryObserver> obs) {
        observers.erase(remove(observers.begin(), observers.end(), obs), observers.end());
    }
    void notify(const string& msg, const string& id) {
        for (auto& obs : observers) obs->update(msg, id);
    }
};

class CustomerNotifier : public IDeliveryObserver {
public:
    void update(const string& msg, const string& id) override {
        cout << "   [Сповіщення клієнту] Замовлення " << id << ": " << msg << "\n";
    }
};

class AccountingSystem : public IDeliveryObserver {
public:
    void update(const string& msg, const string& id) override {
        cout << "   [Бухгалтерія] Запис для " << id << ": статус -> " << msg << "\n";
    }
};

class AdminDashboard : public IDeliveryObserver {
public:
    void update(const string& msg, const string& id) override {
        cout << "   [Адмін-панель] " << id << " -> " << msg << "\n";
    }
};

// ============================================================
//  TRANSPORT та PROXY
// ============================================================
class Transport : public DeliverySubject {
protected:
    string unitID;
    string originAddress, destinationAddress;
    double totalDistance, cargoWeight;
    int cargoPriority;
public:
    Transport(string id, string origin, string dest,
        double dist, double weight, int priority)
        : unitID(id), originAddress(origin), destinationAddress(dest),
        totalDistance(dist), cargoWeight(weight), cargoPriority(priority) {}
    virtual ~Transport() = default;
    virtual void deliver() = 0;
    virtual double calculateEstimatedCost() = 0;
    string getUnitID() const { return unitID; }
    string getOrigin() const { return originAddress; }
    string getDest()   const { return destinationAddress; }
};

// --- Proxy: контроль доступу ---
class TransportProxy : public Transport {
    unique_ptr<Transport> realTransport;
    User* currentUser;
public:
    TransportProxy(unique_ptr<Transport> t, User* u)
        : Transport(t->getUnitID(), t->getOrigin(), t->getDest(), 0, 0, 0),
        realTransport(move(t)), currentUser(u) {}

    void deliver() override {
        cout << "\n   [Перевірка доступу] Користувач: " << currentUser->getName()
            << " (роль: " << currentUser->getRole() << ")\n";
        if (currentUser->isLogist()) {
            cout << "   [Доступ дозволено] Запуск доставки...\n";
            realTransport->deliver();
        }
        else {
            cout << "   [Доступ ЗАБОРОНЕНО] Недостатньо прав для запуску доставки.\n";
        }
    }
    double calculateEstimatedCost() override {
        return realTransport->calculateEstimatedCost();
    }
};

// ============================================================
//  CONCRETE TRANSPORTS
// ============================================================
class ExpressPlane : public Transport {
    string flightNumber, airlineName;
public:
    ExpressPlane(string id, string origin, string dest,
        double dist, double weight, int priority,
        string flight, string airline)
        : Transport(id, origin, dest, dist, weight, priority),
        flightNumber(flight), airlineName(airline) {}
    void deliver() override {
        cout << "   [Авіа-експрес] Рейс " << flightNumber
            << " (" << airlineName << "): " << originAddress << " -> " << destinationAddress << "\n";
    }
    double calculateEstimatedCost() override { return (totalDistance * 0.5) + (cargoWeight * 5.0); }
};

class EconomyTruck : public Transport {
    string licensePlate, driverName;
public:
    EconomyTruck(string id, string origin, string dest,
        double dist, double weight, int priority,
        string plate, string driver)
        : Transport(id, origin, dest, dist, weight, priority),
        licensePlate(plate), driverName(driver) {}
    void deliver() override {
        cout << "   [Вантажівка] Номер " << licensePlate
            << " (Водій: " << driverName << "): -> " << destinationAddress << "\n";
    }
    double calculateEstimatedCost() override { return (totalDistance * 0.1) + (cargoWeight * 0.5); }
};

// ============================================================
//  DECORATOR PATTERN
// ============================================================
class TransportDecorator : public Transport {
protected:
    unique_ptr<Transport> wrapped;
public:
    TransportDecorator(unique_ptr<Transport> t)
        : Transport(t->getUnitID(), t->getOrigin(), t->getDest(), 0, 0, 0),
        wrapped(move(t)) {}
    void deliver() override { wrapped->deliver(); }
    double calculateEstimatedCost() override { return wrapped->calculateEstimatedCost(); }
};

class InsuranceDecorator : public TransportDecorator {
    double fee;
public:
    InsuranceDecorator(unique_ptr<Transport> t, double f)
        : TransportDecorator(move(t)), fee(f) {}
    void deliver() override {
        TransportDecorator::deliver();
        cout << "   -> [Послуга] Застрахований вантаж (внесок: " << fee << " USD)\n";
    }
    double calculateEstimatedCost() override {
        return TransportDecorator::calculateEstimatedCost() + fee;
    }
};

class FragileHandlingDecorator : public TransportDecorator {
    double fee;
public:
    FragileHandlingDecorator(unique_ptr<Transport> t, double f)
        : TransportDecorator(move(t)), fee(f) {}
    void deliver() override {
        cout << "   !!! УВАГА: КРИХКИЙ ВАНТАЖ !!!\n";
        TransportDecorator::deliver();
        cout << "   -> [Послуга] Спеціальне поводження\n";
    }
    double calculateEstimatedCost() override {
        return TransportDecorator::calculateEstimatedCost() + fee;
    }
};

class PriorityDeliveryDecorator : public TransportDecorator {
    double multiplier;
public:
    PriorityDeliveryDecorator(unique_ptr<Transport> t, double m)
        : TransportDecorator(move(t)), multiplier(m) {}
    void deliver() override {
        cout << "   [!] ПРІОРИТЕТНА ДОСТАВКА [!]\n";
        TransportDecorator::deliver();
    }
    double calculateEstimatedCost() override {
        return TransportDecorator::calculateEstimatedCost() * multiplier;
    }
};

// ============================================================
//  ABSTRACT FACTORY: Продукт Б (Документи)
// ============================================================
class IDeliveryDocument {
public:
    virtual ~IDeliveryDocument() = default;
    virtual void print() = 0;
};

class AirWaybill : public IDeliveryDocument {
public:
    void print() override {
        cout << "   [Документ] Згенеровано міжнародну Авіанакладну (Air Waybill).\n";
    }
};

class GroundWaybill : public IDeliveryDocument {
public:
    void print() override {
        cout << "   [Документ] Згенеровано товарно-транспортну накладну (ТТН).\n";
    }
};

// ============================================================
//  ABSTRACT FACTORY: Сімейства об'єктів (Транспорт + Документ)
// ============================================================
class LogisticsFactory {
public:
    virtual ~LogisticsFactory() = default;
    // Створює продукт А (Транспорт)
    virtual unique_ptr<Transport> createTransport(
        string id, string origin, string dest,
        double dist, double weight, int priority,
        string s1, string s2) = 0;

    // Створює продукт Б (Документ)
    virtual unique_ptr<IDeliveryDocument> createDocument() = 0;
};

class ExpressDeliveryFactory : public LogisticsFactory {
public:
    unique_ptr<Transport> createTransport(
        string id, string origin, string dest,
        double dist, double weight, int priority,
        string s1, string s2) override {
        return make_unique<ExpressPlane>(id, origin, dest, dist, weight, priority, s1, s2);
    }
    unique_ptr<IDeliveryDocument> createDocument() override {
        return make_unique<AirWaybill>(); // Літаку видаємо авіанакладну
    }
};

class EconomyDeliveryFactory : public LogisticsFactory {
public:
    unique_ptr<Transport> createTransport(
        string id, string origin, string dest,
        double dist, double weight, int priority,
        string s1, string s2) override {
        return make_unique<EconomyTruck>(id, origin, dest, dist, weight, priority, s1, s2);
    }
    unique_ptr<IDeliveryDocument> createDocument() override {
        return make_unique<GroundWaybill>(); // Вантажівці видаємо ТТН
    }
};

// ============================================================
//  STRATEGY PATTERN
// ============================================================
class IDeliveryStrategy {
public:
    virtual ~IDeliveryStrategy() = default;
    virtual unique_ptr<Transport> execute(
        string id, string origin, string dest,
        double dist, double weight, int priority) = 0;
    virtual string getName() const = 0;
};

class AirPriorityStrategy : public IDeliveryStrategy {
    ExpressDeliveryFactory factory;
public:
    unique_ptr<Transport> execute(string id, string origin, string dest, double dist, double weight, int priority) override {
        auto t = factory.createTransport(id, origin, dest, dist, weight, 1, "FL-777", "SkyLogistics");
        auto doc = factory.createDocument();
        doc->print(); 

        return make_unique<PriorityDeliveryDecorator>(move(t), 1.5);
    }
    string getName() const override { return "Авіа-пріоритет"; }
};

class LandEconomyStrategy : public IDeliveryStrategy {
    EconomyDeliveryFactory factory;
public:
    unique_ptr<Transport> execute(string id, string origin, string dest, double dist, double weight, int priority) override {
        auto t = factory.createTransport(id, origin, dest, dist, weight, 3, "TR-999", "Ivan Kovalenko");
        auto doc = factory.createDocument();
        doc->print();

        return t; 
    }
    string getName() const override { return "Наземна економ"; }
};

class OptimalSecureStrategy : public IDeliveryStrategy {
    EconomyDeliveryFactory factory;
public:
    unique_ptr<Transport> execute(string id, string origin, string dest, double dist, double weight, int priority) override {
        auto t = factory.createTransport(id, origin, dest, dist, weight, priority, "SEC-01", "SecureLogistics");
        auto doc = factory.createDocument();
        doc->print();

        t = make_unique<InsuranceDecorator>(move(t), 100.0);
        return make_unique<FragileHandlingDecorator>(move(t), 30.0);
    }
    string getName() const override { return "Оптимально-безпечна"; }
};

// ============================================================
//  CHAIN OF RESPONSIBILITY
// ============================================================
class BaseHandler {
protected:
    BaseHandler* nextHandler = nullptr;
public:
    virtual ~BaseHandler() = default;
    BaseHandler* setNext(BaseHandler* next) {
        nextHandler = next;
        return next;
    }
    virtual bool handle(const string& id, double weight, const string& dest) {
        if (nextHandler) return nextHandler->handle(id, weight, dest);
        return true;
    }
};

class TechnicalInspectionHandler : public BaseHandler {
public:
    bool handle(const string& id, double weight, const string& dest) override {
        cout << "   [Перевірка] Технічний огляд замовлення " << id << "...\n";
        if (weight > 1000.0) {
            cout << "   >> ВІДМОВЛЕНО: Вантаж задяжкий (" << weight << " кг)!\n";
            return false;
        }
        cout << "   >> Перевірка ваги: пройдено.\n";
        return BaseHandler::handle(id, weight, dest);
    }
};

class CustomsVerificationHandler : public BaseHandler {
    unordered_set<string> internationalCities;
public:
    CustomsVerificationHandler(unordered_set<string> cities)
        : internationalCities(move(cities)) {}
    bool handle(const string& id, double weight, const string& dest) override {
        cout << "   [Перевірка] Митний контроль для: " << dest << "...\n";
        if (internationalCities.count(dest)) {
            cout << "   >> Міжнародний транзит: документи підтверджено.\n";
        }
        else {
            cout << "   >> Внутрішня доставка: спрощений митний контроль.\n";
        }
        return BaseHandler::handle(id, weight, dest);
    }
};

class PaymentValidatorHandler : public BaseHandler {
    function<bool(const string&)> isPaymentFailed;
public:
    PaymentValidatorHandler(function<bool(const string&)> checker)
        : isPaymentFailed(move(checker)) {}
    bool handle(const string& id, double weight, const string& dest) override {
        cout << "   [Перевірка] Оплата для замовлення " << id << "...\n";
        if (isPaymentFailed(id)) {
            cout << "   >> ВІДМОВЛЕНО: Оплата не отримана!\n";
            return false;
        }
        cout << "   >> Оплата підтверджена.\n";
        return BaseHandler::handle(id, weight, dest);
    }
};

// ============================================================
//  STATE PATTERN (інтегрований з Observer)
// ============================================================
class DeliveryOrder; // forward declaration

class IState {
public:
    virtual ~IState() = default;
    virtual void handle(DeliveryOrder* ctx) = 0;
    virtual void cancel(DeliveryOrder* ctx) = 0;
    virtual string getStatusName() const = 0;
};

class CreatedState : public IState {
public:
    void handle(DeliveryOrder* ctx) override;
    void cancel(DeliveryOrder* ctx) override;
    string getStatusName() const override { return "Створено"; }
};

class InTransitState : public IState {
public:
    void handle(DeliveryOrder* ctx) override;
    void cancel(DeliveryOrder* ctx) override {
        cout << "   Неможливо скасувати: вантаж вже в дорозі!\n";
    }
    string getStatusName() const override { return "В дорозі"; }
};

class ArrivedState : public IState {
public:
    void handle(DeliveryOrder* ctx) override;
    void cancel(DeliveryOrder* ctx) override {
        cout << "   Неможливо скасувати: вантаж вже прибув на місце.\n";
    }
    string getStatusName() const override { return "Прибув"; }
};

class DeliveredState : public IState {
public:
    void handle(DeliveryOrder* ctx) override {
        cout << "   Замовлення вже доставлено. Фінальний стан.\n";
    }
    void cancel(DeliveryOrder* ctx) override {
        cout << "   Неможливо скасувати завершену доставку.\n";
    }
    string getStatusName() const override { return "Доставлено"; }
};

class CanceledState : public IState {
public:
    void handle(DeliveryOrder* ctx) override {
        cout << "   Помилка: Замовлення скасовано, подальший рух неможливий.\n";
    }
    void cancel(DeliveryOrder* ctx) override {
        cout << "   Замовлення вже скасовано.\n";
    }
    string getStatusName() const override { return "Скасовано"; }
};

// ============================================================
//  COMPOSITE PATTERN — дерево вантажів
// ============================================================
class ICargoComponent {
public:
    virtual ~ICargoComponent() = default;
    virtual double getWeight() const = 0;
    virtual void printStructure(const string& indent = "") const = 0;
    virtual string serialize() const = 0;
    virtual void add(shared_ptr<ICargoComponent>) {
        cout << "   [!] Операція add() не підтримується для листового вузла!\n";
    }
};

class ElectronicsItem : public ICargoComponent {
    string name; double weight;
public:
    ElectronicsItem(string n, double w) : name(n), weight(w) {}
    double getWeight() const override { return weight; }
    void printStructure(const string& indent = "") const override {
        cout << indent << "[Електроніка] " << name << " (" << weight << " кг)\n";
    }
    string serialize() const override { return "E:" + name + ":" + to_string(weight); }
};

class FoodItem : public ICargoComponent {
    string name; double weight;
public:
    FoodItem(string n, double w) : name(n), weight(w) {}
    double getWeight() const override { return weight; }
    void printStructure(const string& indent = "") const override {
        cout << indent << "[Продукти]    " << name << " (" << weight << " кг)\n";
    }
    string serialize() const override { return "F:" + name + ":" + to_string(weight); }
};

class FragileItem : public ICargoComponent {
    string name; double weight;
public:
    FragileItem(string n, double w) : name(n), weight(w) {}
    double getWeight() const override { return weight; }
    void printStructure(const string& indent = "") const override {
        cout << indent << "[Крихкий]     " << name << " (" << weight << " кг)\n";
    }
    string serialize() const override { return "R:" + name + ":" + to_string(weight); }
};

class ShippingBox : public ICargoComponent {
    string boxId;
    vector<shared_ptr<ICargoComponent>> children;
public:
    ShippingBox(string id) : boxId(id) {}
    double getWeight() const override {
        double total = 0;
        for (auto& c : children) total += c->getWeight();
        return total;
    }
    void add(shared_ptr<ICargoComponent> c) override { children.push_back(c); }
    void printStructure(const string& indent = "") const override {
        cout << indent << "[Коробка] " << boxId << " (разом: " << getWeight() << " кг)\n";
        for (auto& c : children) c->printStructure(indent + "  |  ");
    }
    string serialize() const override {
        string res = "B:" + boxId + "[";
        for (size_t i = 0; i < children.size(); ++i) {
            res += children[i]->serialize();
            if (i < children.size() - 1) res += ",";
        }
        res += "]";
        return res;
    }
};

class Shipment : public ICargoComponent {
    string shipmentId;
    vector<shared_ptr<ICargoComponent>> children;
public:
    Shipment(string id) : shipmentId(id) {}
    double getWeight() const override {
        double total = 0;
        for (auto& c : children) total += c->getWeight();
        return total;
    }
    void add(shared_ptr<ICargoComponent> c) override { children.push_back(c); }
    void printStructure(const string& indent = "") const override {
        cout << indent << "[Відправлення] " << shipmentId
            << " (загальна вага: " << getWeight() << " кг)\n";
        for (auto& c : children) c->printStructure(indent + "  |  ");
    }
    string serialize() const override {
        string res = "";
        for (size_t i = 0; i < children.size(); ++i) {
            res += children[i]->serialize();
            if (i < children.size() - 1) res += ";";
        }
        return res;
    }
};

// ============================================================
//  DELIVERY ORDER: State + Observer + Composite
// ============================================================
struct DeliveryRecord {
    string id;
    string origin;
    string destination;
    double weight;
    double price;
    string strategyName;
    string status;
    string cargoType;
};

class DeliveryOrder {
    string orderId;
    unique_ptr<IState> currentState;
    DeliverySubject subject;
    shared_ptr<Shipment> cargoTree;
public:
    DeliveryOrder(const string& id, shared_ptr<Shipment> tree)
        : orderId(id), cargoTree(tree) {
        currentState = make_unique<CreatedState>();
    }

    DeliverySubject& getSubject() { return subject; }

    void setState(unique_ptr<IState> s) {
        currentState = move(s);
        subject.notify(currentState->getStatusName(), orderId);
    }

    void nextStep() { currentState->handle(this); }
    void cancelOrder() { currentState->cancel(this); }

    string getStatus()  const { return currentState->getStatusName(); }
    string getOrderId() const { return orderId; }

    void printCargoTree() const {
        cout << "\n  Ієрархія вантажів для замовлення " << orderId << ":\n";
        cargoTree->printStructure("  ");
    }

    void updateCargoTree(shared_ptr<Shipment> newTree) {
        cargoTree = newTree;
    }
};

// State transitions
void CreatedState::handle(DeliveryOrder* ctx) {
    ctx->setState(make_unique<InTransitState>());
}

void CreatedState::cancel(DeliveryOrder* ctx) {
    cout << "   Замовлення успішно скасовано на етапі створення.\n";
    ctx->setState(make_unique<CanceledState>());
}

void InTransitState::handle(DeliveryOrder* ctx) {
    ctx->setState(make_unique<ArrivedState>());
}
void ArrivedState::handle(DeliveryOrder* ctx) {
    ctx->setState(make_unique<DeliveredState>());
}

// ============================================================
//  ЗБЕРЕЖЕННЯ / ЗАВАНТАЖЕННЯ ЗАМОВЛЕНЬ
// ============================================================

shared_ptr<Shipment> deserializeCargoTree(const string& shipmentId, const string& data) {
    auto shipment = make_shared<Shipment>(shipmentId);

    if (data.empty() || data.find("B:") == string::npos) {
        auto box = make_shared<ShippingBox>("BOX-RESTORED");
        box->add(make_shared<ElectronicsItem>(data.empty() ? "Вантаж" : data, 0.0));
        shipment->add(box);
        return shipment;
    }

    stringstream ss(data);
    string boxStr;
    while (getline(ss, boxStr, ';')) {
        if (boxStr.empty()) continue;
        size_t openBr = boxStr.find('[');
        size_t closeBr = boxStr.rfind(']');
        if (openBr == string::npos || closeBr == string::npos) continue;

        string boxId = boxStr.substr(2, openBr - 2);
        auto box = make_shared<ShippingBox>(boxId);

        string itemsStr = boxStr.substr(openBr + 1, closeBr - openBr - 1);
        stringstream ssItems(itemsStr);
        string itemStr;
        while (getline(ssItems, itemStr, ',')) {
            if (itemStr.empty()) continue;
            stringstream ssProps(itemStr);
            string tCode, name, wStr;
            getline(ssProps, tCode, ':');
            getline(ssProps, name, ':');
            getline(ssProps, wStr, ':');

            double w = 0.0;
            try { w = stod(wStr); }
            catch (...) {}

            if (tCode == "E") box->add(make_shared<ElectronicsItem>(name, w));
            else if (tCode == "F") box->add(make_shared<FoodItem>(name, w));
            else if (tCode == "R") box->add(make_shared<FragileItem>(name, w));
        }
        shipment->add(box);
    }
    return shipment;
}

const string DELIVERIES_FILE = "deliveries.txt";

void saveDelivery(const DeliveryRecord& rec) {
    ofstream f(DELIVERIES_FILE, ios::app);
    if (!f.is_open()) return;
    f << rec.id << "|" << rec.origin << "|" << rec.destination
        << "|" << fixed << setprecision(2) << rec.weight
        << "|" << fixed << setprecision(2) << rec.price
        << "|" << rec.strategyName << "|" << rec.status
        << "|" << rec.cargoType << "\n";
}

vector<DeliveryRecord> loadDeliveries() {
    vector<DeliveryRecord> records;
    ifstream f(DELIVERIES_FILE);
    if (!f.is_open()) return records;

    string line;
    set<string> seenIDs;
    while (getline(f, line)) {
        if (line.empty()) continue;
        istringstream ss(line);
        DeliveryRecord rec;
        getline(ss, rec.id, '|');
        getline(ss, rec.origin, '|');
        getline(ss, rec.destination, '|');
        string w; getline(ss, w, '|'); rec.weight = stod(w);
        string p; getline(ss, p, '|'); rec.price = stod(p);
        getline(ss, rec.strategyName, '|');
        getline(ss, rec.status, '|');
        getline(ss, rec.cargoType, '|');

        if (!seenIDs.insert(rec.id).second) {
            cout << "[!] ПОМИЛКА ЦІЛІСНОСТІ: дублікат ID доставки \"" << rec.id
                << "\" у файлі. Запис пропущено.\n";
            continue;
        }

        if (!deliveryRegistry.contains(rec.id)) {
            deliveryRegistry.registerID(rec.id);
        }

        records.push_back(rec);
    }
    return records;
}

// Оновлює ЛИШЕ статус замовлення у файлі
void updateDeliveryStatus(const string& id, const string& newStatus) {
    vector<DeliveryRecord> all = loadDeliveries();
    ofstream f(DELIVERIES_FILE, ios::trunc);
    for (auto& rec : all) {
        if (rec.id == id) rec.status = newStatus;
        f << rec.id << "|" << rec.origin << "|" << rec.destination
            << "|" << fixed << setprecision(2) << rec.weight
            << "|" << fixed << setprecision(2) << rec.price
            << "|" << rec.strategyName << "|" << rec.status
            << "|" << rec.cargoType << "\n";
    }
}

// Оновлює ПОВНИЙ запис замовлення у файлі (для редагування)
void updateDeliveryRecord(const DeliveryRecord& updated) {
    vector<DeliveryRecord> all = loadDeliveries();
    ofstream f(DELIVERIES_FILE, ios::trunc);
    for (auto& rec : all) {
        const DeliveryRecord& out = (rec.id == updated.id) ? updated : rec;
        f << out.id << "|" << out.origin << "|" << out.destination
            << "|" << fixed << setprecision(2) << out.weight
            << "|" << fixed << setprecision(2) << out.price
            << "|" << out.strategyName << "|" << out.status
            << "|" << out.cargoType << "\n";
    }
}

// ============================================================
//  ЗАВАНТАЖЕННЯ МІЖНАРОДНИХ МІСТ (КОНФІГУРАЦІЯ)
// ============================================================
unordered_set<string> loadInternationalCities(const string& filename) {
    unordered_set<string> cities;
    ifstream f(filename);

    if (!f.is_open()) {
        cout << "   [!] Увага: файл конфігурації '" << filename << "' не знайдено.\n";
        cout << "   [!] Використовується базовий список міст.\n";
        return { "Варшава", "Берлін", "Відень", "Прага", "Лондон" };
    }

    string city;
    while (getline(f, city)) {
        // Очищаємо від випадкових пробілів у кінці (важливо для текстових файлів Windows)
        city.erase(city.find_last_not_of(" \n\r\t") + 1);
        if (!city.empty()) {
            cities.insert(city);
        }
    }
    return cities;
}

// ============================================================
//  FACADE
// ============================================================
class LogisticsSystemFacade {
    CargoFactory cargoFactory;

    TechnicalInspectionHandler techHandler;
    CustomsVerificationHandler customsHandler;
    PaymentValidatorHandler paymentHandler{ [](const string& id) {
        return false;
    } };

public:
    LogisticsSystemFacade()
        : customsHandler(loadInternationalCities("international_cities.txt"))
    {
        techHandler.setNext(&customsHandler);
        customsHandler.setNext(&paymentHandler);
    }
    // Надає доступ до фабрики для підменю (Visitor + Flyweight)
    CargoFactory& getCargoFactory() { return cargoFactory; }

    unique_ptr<DeliveryOrder> createDelivery(
        User* user,
        const string& id,
        const string& origin,
        const string& dest,
        double dist,
        int strategyChoice,
        shared_ptr<Shipment> cargoTree)
    {
        double totalWeight = cargoTree->getWeight();

        cout << "\n  --- Запуск процесу для замовлення: " << id << " ---\n";

        if (!deliveryRegistry.registerID(id)) {
            return nullptr;
        }

        cout << "\n  Багатоетапна перевірка замовлення...\n";
        if (!techHandler.handle(id, totalWeight, dest)) {
            deliveryRegistry.remove(id);
            return nullptr;
        }
        cout << "  Всі перевірки пройдено успішно.\n\n";

        unique_ptr<IDeliveryStrategy> strategy;
        if (strategyChoice == 1) {
            strategy = make_unique<AirPriorityStrategy>();
        }
        else if (strategyChoice == 2) {
            strategy = make_unique<LandEconomyStrategy>();
        }
        else {
            strategy = make_unique<OptimalSecureStrategy>();
        }
        string stratName = strategy->getName();

        auto transport = strategy->execute(id, origin, dest, dist, totalWeight, 1);
        auto proxy = make_unique<TransportProxy>(move(transport), user);

        cout << "  Запуск транспортування:\n";
        proxy->deliver();

        double finalPrice = proxy->calculateEstimatedCost();
        cout << "\n  Орієнтовна вартість: "
            << fixed << setprecision(2)
            << finalPrice << " USD\n";

        DeliveryRecord rec{ id, origin, dest, totalWeight, finalPrice, stratName, "Створено", cargoTree->serialize() };
        saveDelivery(rec);

        cout << "\n  Ієрархія вантажу сформована. Загальна вага: " << totalWeight << " кг\n";

        auto order = make_unique<DeliveryOrder>(id, cargoTree);
        cout << "\n  Замовлення " << id << " успішно створено! Статус: "
            << order->getStatus() << "\n";
        return order;
    }

    // Редагування існуючого замовлення
    bool editDelivery(
        User* user,
        DeliveryOrder* order,
        const string& currentOrigin, 
        const string& newDest,
        double newDist,
        shared_ptr<Shipment> newCargoTree,
        int strategyChoice)
    {
        const string& id = order->getOrderId();
        double totalWeight = newCargoTree->getWeight();

        cout << "\n  --- Повторна валідація після редагування: " << id << " ---\n";

        // повторна перевірка нових даних
        if (!techHandler.handle(id, totalWeight, newDest)) {
            cout << "  [!] Редагування скасовано: замовлення не пройшло перевірку.\n";
            return false;
        }
        cout << "  Всі перевірки пройдено успішно.\n\n";

        // Вибір стратегії для отримання назви та базової вартості
        unique_ptr<IDeliveryStrategy> strategy;
        if (strategyChoice == 1)      strategy = make_unique<AirPriorityStrategy>();
        else if (strategyChoice == 2) strategy = make_unique<LandEconomyStrategy>();
        else                          strategy = make_unique<OptimalSecureStrategy>();
        string stratName = strategy->getName();

        // Створюємо транспорт через стратегію (через Proxy з перевіркою прав)
        auto transport = strategy->execute(id, currentOrigin, newDest, newDist, totalWeight, 1);
        auto proxy = make_unique<TransportProxy>(move(transport), user);

        cout << "  Оновлений маршрут:\n";
        proxy->deliver();

        double basePrice = proxy->calculateEstimatedCost();

        cout << "\n  Підсумкова вартість доставки (включно зі зборами стратегії): "
            << fixed << setprecision(2) << basePrice << " USD\n";

        // Оновлення запису у файлі
        DeliveryRecord rec{
            id,
            currentOrigin,  
            newDest,
            totalWeight,
            basePrice,
            stratName,
            order->getStatus(),
            newCargoTree->serialize()
        };
        updateDeliveryRecord(rec);

        cout << "\n  Замовлення " << id << " успішно оновлено!\n";
        return true;
    }

    // Створення нового користувача
    bool createUserAccount(User* currentUser, const string& login, const string& password, const string& role) {
        if (!currentUser->isAdmin()) {
            return false;
        }
        // Перевірка реєстру
        if (userRegistry.contains(login)) {
            return false;
        }

        // Запис у файл
        ofstream f("users.txt", ios::app);
        if (!f.is_open()) {
            return false;
        }
        f << "\n" << login << " " << password << " " << role;
        f.close();

        // Оновлення реєстру
        userRegistry.registerID(login);
        return true;
    }
};

// ============================================================
//  MENU CONTROLLER
// ============================================================
class MenuController {
    User* user;
    LogisticsSystemFacade facade;
    vector<unique_ptr<DeliveryOrder>> activeOrders;

    shared_ptr<CustomerNotifier> customerObs;
    shared_ptr<AccountingSystem> accountingObs;
    shared_ptr<AdminDashboard> adminObs;

    bool customerEnabled = true;
    bool accountingEnabled = true;
    bool adminEnabled = true;

    void printSeparator(char c = '-', int w = 55) {
        cout << string(w, c) << "\n";
    }

    void printHeader(const string& title) {
        cout << "\n";
        printSeparator('=');
        cout << "  " << title << "\n";
        printSeparator('=');
    }

    // Зчитує та валідує дату у форматі DD.MM.YYYY (не раніше сьогодні)
    string inputDate(const string& prompt) {
        while (true) {
            cout << "  " << prompt;
            if (cin.peek() == '\n') cin.ignore();
            string s;
            getline(cin, s);

            // Перевірка формату: рівно 10 символів, крапки на позиціях 2 і 5
            if (s.size() != 10 || s[2] != '.' || s[5] != '.') {
                cout << "  [!] Невірний формат. Введіть дату як DD.MM.YYYY (напр., 10.12.2026)\n";
                continue;
            }

            // Перевірка що всі інші символи — цифри
            bool allDigits = true;
            for (int i : {0, 1, 3, 4, 6, 7, 8, 9}) {
                if (!isdigit(s[i])) { allDigits = false; break; }
            }
            if (!allDigits) {
                cout << "  [!] Дата повинна містити лише цифри та крапки.\n";
                continue;
            }

            int day = stoi(s.substr(0, 2));
            int month = stoi(s.substr(3, 2));
            int year = stoi(s.substr(6, 4));

            // Перевірка діапазонів
            if (month < 1 || month > 12 || day < 1 || day > 31 || year < 2000) {
                cout << "  [!] Некоректна дата. Перевірте день, місяць і рік.\n";
                continue;
            }

            // Перевірка що дата не в минулому (порівняння з поточною датою)
            time_t now = time(nullptr);
            tm* today = localtime(&now);
            int curYear = today->tm_year + 1900;
            int curMonth = today->tm_mon + 1;
            int curDay = today->tm_mday;

            if (year < curYear ||
                (year == curYear && month < curMonth) ||
                (year == curYear && month == curMonth && day < curDay)) {
                cout << "  [!] Термін придатності вже минув. Введіть майбутню дату.\n";
                continue;
            }

            return s;
        }
    }

    // Зчитує рядок (з пробілами)
    string inputString(const string& prompt) {
        cout << "  " << prompt;
        // ВИПРАВЛЕНО: cin >> обрізав рядки з пробілами (напр. "Нью Йорк").
        // Очищаємо буфер перед getline, щоб не схопити залишковий '\n'.
        if (cin.peek() == '\n') cin.ignore();
        string s;
        getline(cin, s);
        return s;
    }

    double inputDouble(const string& prompt) {
        cout << "  " << prompt;
        double v;
        while (!(cin >> v)) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "  Невірне значення. Спробуйте ще: ";
        }
        return v;
    }

    int inputInt(const string& prompt, int lo, int hi) {
        cout << "  " << prompt;
        int v;
        while (!(cin >> v) || v < lo || v > hi) {
            cin.clear();
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cout << "  Введіть число від " << lo << " до " << hi << ": ";
        }
        return v;
    }

    void menuCreateOrder() {
        if (!user->isLogist()) {
            cout << "\n  [!] Недостатньо прав для створення замовлень.\n";
            return;
        }
        printHeader("НОВЕ ЗАМОВЛЕННЯ");

        string id;
        while (true) {
            cout << "  Спосіб введення ID замовлення:\n";
            cout << "  1. Автоматична генерація\n";
            cout << "  2. Ввести вручну\n";
            int idChoice = inputInt("Ваш вибір (1-2): ", 1, 2);

            if (idChoice == 1) {
                id = generateID("DEL");
                cout << "  Згенерований ID: " << id << "\n";
            }
            else {
                id = inputString("Введіть ID замовлення: ");
            }

            if (deliveryRegistry.contains(id)) {
                cout << "\n  [!] ПОМИЛКА ЦІЛІСНОСТІ: Доставка з ID \"" << id << "\" вже існує!\n";
                cout << "  Будь ласка, використайте інший ідентифікатор.\n\n";
            }
            else {
                break;
            }
        }

        string origin = inputString("Місто відправлення: ");
        string dest = inputString("Місто призначення: ");
        double dist = inputDouble("Відстань (км): ");

        cout << "\n  --- Формування вантажу ---\n";
        auto shipmentTree = make_shared<Shipment>(id);
        int boxCounter = 1;
        bool addMoreBoxes = true;

        while (addMoreBoxes) {
            string boxId = "BOX-" + to_string(boxCounter++);
            auto box = make_shared<ShippingBox>(boxId);
            cout << "\n  >> Створено коробку: " << boxId << "\n";

            bool addMoreItems = true;
            while (addMoreItems) {
                cout << "\n  Додавання товару в " << boxId << ":\n";
                cout << "  1. Електроніка\n  2. Продукти харчування\n  3. Крихкий вантаж\n";
                int cargoChoice = inputInt("Ваш вибір (1-3): ", 1, 3);
                string detail = inputString("Назва товару: ");
                double weight = inputDouble("Вага (кг): ");

                if (cargoChoice == 1) {
                    box->add(make_shared<ElectronicsItem>(detail, weight));
                }
                else if (cargoChoice == 2) {
                    box->add(make_shared<FoodItem>(detail, weight));
                }
                else {
                    box->add(make_shared<FragileItem>(detail, weight));
                }

                addMoreItems = (inputInt("\n  Додати ще товар у ЦЮ коробку? (1 - так, 0 - ні): ", 0, 1) == 1);
            }

            shipmentTree->add(box);
            addMoreBoxes = (inputInt("\n  Додати ще одну КОРОБКУ до відправлення? (1 - так, 0 - ні): ", 0, 1) == 1);
        }

        cout << "\n  Стратегія доставки:\n";
        cout << "  1. Авіа-пріоритет (швидко, дорого)\n";
        cout << "  2. Наземна економ (повільно, дешево)\n";
        cout << "  3. Оптимально-безпечна (для крихких товарів)\n";
        int strategy = inputInt("Ваш вибір (1-3): ", 1, 3);

        auto order = facade.createDelivery(user, id, origin, dest, dist, strategy, shipmentTree);

        if (order) {
            if (customerEnabled) order->getSubject().attach(customerObs);
            if (accountingEnabled) order->getSubject().attach(accountingObs);
            if (adminEnabled) order->getSubject().attach(adminObs);

            activeOrders.push_back(move(order));
        }
    }
    
    void menuEditOrder() {
        if (!user->isLogist()) {
            cout << "\n  [!] Недостатньо прав для редагування замовлень.\n";
            return;
        }
        if (activeOrders.empty()) {
            cout << "\n  Немає активних замовлень у поточній сесії.\n";
            return;
        }

        printHeader("РЕДАГУВАННЯ ЗАМОВЛЕННЯ");

        // Показуємо лише замовлення у стані "Створено"
        vector<int> editableIndices;
        cout << "  Замовлення, доступні для редагування (лише стан \"Створено\"):\n\n";
        for (size_t i = 0; i < activeOrders.size(); ++i) {
            if (activeOrders[i]->getStatus() == "Створено") {
                editableIndices.push_back((int)i);
                cout << "  " << editableIndices.size() << ". "
                    << activeOrders[i]->getOrderId()
                    << " [" << activeOrders[i]->getStatus() << "]\n";
            }
        }

        if (editableIndices.empty()) {
            cout << "  Немає замовлень у стані \"Створено\".\n";
            cout << "  Редагування дозволено лише до початку транспортування.\n";
            return;
        }

        int sel = inputInt("\n  Виберіть замовлення для редагування (номер): ",
            1, (int)editableIndices.size());
        int orderIdx = editableIndices[sel - 1];
        auto& order = activeOrders[orderIdx];

        cout << "\n  Поточні дані замовлення: " << order->getOrderId() << "\n";
        order->printCargoTree();

        // Зчитуємо поточний origin з файлу, щоб не втратити його
        string currentOrigin = "—";
        {
            auto records = loadDeliveries();
            for (auto& r : records) {
                if (r.id == order->getOrderId()) {
                    currentOrigin = r.origin;
                    break;
                }
            }
        }
        cout << "\n  Місто відправлення (незмінне): " << currentOrigin << "\n";

        // Нові дані
        string newDest = inputString("Нове місто призначення: ");
        double newDist = inputDouble("Нова відстань (км): ");

        // Перезбирання ієрархії вантажу
        cout << "\n  --- Перезбирання вантажу ---\n";
        auto newShipment = make_shared<Shipment>(order->getOrderId());
        int boxCounter = 1;
        bool addMoreBoxes = true;

        while (addMoreBoxes) {
            string boxId = "BOX-" + to_string(boxCounter++);
            auto box = make_shared<ShippingBox>(boxId);
            cout << "\n  >> Створено коробку: " << boxId << "\n";

            bool addMoreItems = true;
            while (addMoreItems) {
                cout << "\n  Додавання товару в " << boxId << ":\n";
                cout << "  1. Електроніка\n  2. Продукти харчування\n  3. Крихкий вантаж\n";
                int cargoChoice = inputInt("Ваш вибір (1-3): ", 1, 3);
                string detail = inputString("Назва товару: ");
                double weight = inputDouble("Вага (кг): ");

                if (cargoChoice == 1)      box->add(make_shared<ElectronicsItem>(detail, weight));
                else if (cargoChoice == 2) box->add(make_shared<FoodItem>(detail, weight));
                else                       box->add(make_shared<FragileItem>(detail, weight));

                addMoreItems = (inputInt("\n  Додати ще товар у ЦЮ коробку? (1 - так, 0 - ні): ", 0, 1) == 1);
            }

            newShipment->add(box);
            addMoreBoxes = (inputInt("\n  Додати ще одну КОРОБКУ? (1 - так, 0 - ні): ", 0, 1) == 1);
        }

        cout << "\n  Стратегія доставки:\n";
        cout << "  1. Авіа-пріоритет (швидко, дорого)\n";
        cout << "  2. Наземна економ (повільно, дешево)\n";
        cout << "  3. Оптимально-безпечна (для крихких товарів)\n";
        int strategy = inputInt("Ваш вибір (1-3): ", 1, 3);

        bool success = facade.editDelivery(
            user, order.get(), currentOrigin, newDest, newDist, newShipment, strategy);
        if (success) {
            order->updateCargoTree(newShipment);

            cout << "\n  [Observer] Підписники сповіщені про оновлення:\n";
            order->getSubject().notify("Дані замовлення оновлено", order->getOrderId());
        }
    }

    void menuChangeStatus() {
        if (!user->isLogist()) {
            cout << "\n  [!] Недостатньо прав для зміни статусу.\n";
            return;
        }
        if (activeOrders.empty()) {
            cout << "\n  Немає активних замовлень у поточній сесії.\n";
            return;
        }
        printHeader("ЗМІНА СТАТУСУ ДОСТАВКИ");
        cout << "  Активні замовлення:\n";
        for (size_t i = 0; i < activeOrders.size(); ++i) {
            cout << "  " << (i + 1) << ". " << activeOrders[i]->getOrderId()
                << " [" << activeOrders[i]->getStatus() << "]\n";
        }
        int idx = inputInt("Виберіть замовлення (номер): ", 1, (int)activeOrders.size());
        auto& order = activeOrders[idx - 1];

        cout << "\n  Дії:\n";
        cout << "  1. Перейти до наступного статусу\n";
        cout << "  2. Скасувати замовлення\n";
        int action = inputInt("Ваш вибір (1-2): ", 1, 2);

        cout << "\n  Сповіщення:\n";
        if (action == 1) {
            order->nextStep();
        }
        else {
            order->cancelOrder();
        }
        updateDeliveryStatus(order->getOrderId(), order->getStatus());
    }

    void menuViewCargo() {
        if (activeOrders.empty()) {
            cout << "\n  Немає активних замовлень у поточній сесії.\n";
            return;
        }
        printHeader("ІЄРАРХІЯ ВАНТАЖІВ");
        for (size_t i = 0; i < activeOrders.size(); ++i) {
            cout << "  " << (i + 1) << ". " << activeOrders[i]->getOrderId() << "\n";
        }
        int idx = inputInt("Виберіть замовлення (номер): ", 1, (int)activeOrders.size());
        activeOrders[idx - 1]->printCargoTree();
    }

    // ВИПРАВЛЕНО: метод тепер використовує CargoFactory з фасаду,
    // а не створює нову щоразу — Flyweight-кеш тепер реально працює.
    shared_ptr<CargoType> promptCargoDetails() {
        cout << "  Оберіть категорію вантажу:\n";
        cout << "  1. Електроніка\n";
        cout << "  2. Продукти харчування\n";
        cout << "  3. Крихкий вантаж\n";
        int c = inputInt("Ваш вибір: ", 1, 3);

        CargoFactory& factory = facade.getCargoFactory();
        if (c == 1) {
            string brand = inputString("Введіть бренд (напр., Asus): ");
            string model = inputString("Введіть модель (напр., ROG): ");
            return factory.getElectronics(brand, model);
        }
        else if (c == 2) {
            string expDate = inputDate("Введіть термін придатності (DD.MM.YYYY, напр., 10.12.2026): ");
            bool isPerishable = inputInt("Це швидкопсувний продукт? (1 - так, 0 - ні): ", 0, 1) == 1;
            return factory.getFood(expDate, isPerishable);
        }
        else {
            double pressure = inputDouble("Максимально допустимий тиск (кПа, напр., 40.5): ");
            return factory.getFragile(pressure);
        }
    }

    void menuCalculateTariff() {
        printHeader("КАЛЬКУЛЯТОР ТАРИФІВ");
        auto ct = promptCargoDetails();
        double weight = inputDouble("Вага вантажу (кг): ");
        double rate = inputDouble("Базова ставка (USD за кг): ");

        cout << "\n  --- Розрахунок додаткових тарифів ---\n";
        PriceOptimizationVisitor priceVisitor(weight, rate);
        ct->accept(priceVisitor);
    }

    void menuExportJson() {
        printHeader("ЕКСПОРТ ВАНТАЖУ");
        auto ct = promptCargoDetails();

        cout << "\n  --- Експорт даних (JSON) ---\n";
        JsonExportVisitor jsonVisitor;
        ct->accept(jsonVisitor);
    }

    void menuViewAllOrders() {
        printHeader("УСІ ЗАМОВЛЕННЯ (БАЗА ДАНИХ)");
        auto records = loadDeliveries();
        if (records.empty()) {
            cout << "  Замовлень не знайдено.\n";
            return;
        }

        cout << left
            << setw(12) << "ID"
            << setw(20) << "Відправлення"
            << setw(20) << "Призначення"
            << setw(8) << "Вага"
            << setw(10) << "Ціна ($)"
            << setw(22) << "Стратегія"
            << "Статус\n";

        printSeparator('-', 100);

        for (auto& r : records) {
            cout << left
                << setw(12) << r.id
                << setw(20) << (r.origin.size() > 19 ? r.origin.substr(0, 17) + ".." : r.origin)
                << setw(20) << (r.destination.size() > 19 ? r.destination.substr(0, 17) + ".." : r.destination)
                << setw(8) << fixed << setprecision(1) << r.weight
                << setw(10) << fixed << setprecision(2) << r.price
                << setw(22) << r.strategyName
                << r.status << "\n";
        }
    }

    void menuViewRegistry() {
        if (!user->isAdmin()) {
            cout << "\n  [!] Доступно тільки для ADMIN.\n";
            return;
        }
        printHeader("РЕЄСТР УНІКАЛЬНИХ ІДЕНТИФІКАТОРІВ");
        cout << "  Зареєстровані ID доставок:\n";
        for (auto& id : deliveryRegistry.getAll()) {
            cout << "    - " << id << "\n";
        }
        cout << "\n  Зареєстровані логіни користувачів:\n";
        for (auto& id : userRegistry.getAll()) {
            cout << "    - " << id << "\n";
        }
    }

    void menuCreateUser() {
        if (!user->isAdmin()) {
            cout << "\n  [!] Доступно тільки для ADMIN.\n";
            return;
        }
        printHeader("СТВОРЕННЯ НОВОГО ОБЛІКОВОГО ЗАПИСУ");

        // --- Збір даних ---
        string newLogin;
        while (true) {
            newLogin = inputString("Введіть логін нового користувача: ");
            if (newLogin.empty() || newLogin.find(' ') != string::npos) {
                cout << "  [!] Логін не може бути порожнім або містити пробіли.\n";
                continue;
            }
            if (userRegistry.contains(newLogin)) {
                cout << "\n  [!] ПОМИЛКА: Користувач \"" << newLogin << "\" вже існує!\n\n";
                continue;
            }
            break;
        }

        string newPassword;
        while (true) {
            newPassword = inputString("Введіть пароль: ");
            if (newPassword.empty() || newPassword.find(' ') != string::npos) {
                cout << "  [!] Пароль не може бути порожнім або містити пробіли.\n";
                continue;
            }
            break;
        }

        cout << "\n  Оберіть роль:\n";
        cout << "  1. ADMIN  (повний доступ)\n";
        cout << "  2. LOGIST (управління замовленнями)\n";
        cout << "  3. GUEST  (тільки перегляд)\n";
        int roleChoice = inputInt("Ваш вибір (1-3): ", 1, 3);

        string newRole = (roleChoice == 1) ? "ADMIN" : (roleChoice == 2) ? "LOGIST" : "GUEST";

        int confirm = inputInt("\n  Підтвердити створення? (1 - так, 0 - ні): ", 0, 1);
        if (confirm == 0) {
            cout << "\n  Операцію скасовано.\n";
            return;
        }

        bool success = facade.createUserAccount(user, newLogin, newPassword, newRole);

        if (success) {
            cout << "\n  Обліковий запис \"" << newLogin << "\" (" << newRole << ") успішно створено!\n";
        }
        else {
            cout << "\n  [!] Системна помилка: не вдалося створити запис (можливо проблема з файлом users.txt).\n";
        }
    }

public:
    MenuController(User* u) : user(u) {
        customerObs = make_shared<CustomerNotifier>();
        accountingObs = make_shared<AccountingSystem>();
        adminObs = make_shared<AdminDashboard>();
    }

    void menuToggleNotifications() {
        printHeader("НАЛАШТУВАННЯ СПОВІЩЕНЬ (Observer Pattern)");
        cout << "  1. Клієнтські сповіщення : " << (customerEnabled ? "[УВІМКНЕНО]" : "[ВИМКНЕНО]") << "\n";
        cout << "  2. Бухгалтерія           : " << (accountingEnabled ? "[УВІМКНЕНО]" : "[ВИМКНЕНО]") << "\n";
        cout << "  3. Адмін-панель          : " << (adminEnabled ? "[УВІМКНЕНО]" : "[ВИМКНЕНО]") << "\n";
        cout << "  0. Назад\n";
        int choice = inputInt("Що змінити (0-3): ", 0, 3);

        if (choice == 0) return;

        bool* targetFlag = nullptr;
        shared_ptr<IDeliveryObserver> targetObs;

        if (choice == 1) { targetFlag = &customerEnabled; targetObs = customerObs; }
        else if (choice == 2) { targetFlag = &accountingEnabled; targetObs = accountingObs; }
        else if (choice == 3) { targetFlag = &adminEnabled; targetObs = adminObs; }

        *targetFlag = !(*targetFlag);

        for (auto& order : activeOrders) {
            if (*targetFlag) {
                order->getSubject().attach(targetObs);
            }
            else {
                order->getSubject().detach(targetObs);
            }
        }
        cout << "\n  >> Статус успішно змінено! Патерн Observer оновив підписки.\n";
    }

    void run() {
        auto saved = loadDeliveries();
        if (!saved.empty()) {
            cout << "\n  Завантажено " << saved.size() << " замовлень з бази даних.\n";

            for (const auto& rec : saved) {
                auto shipment = deserializeCargoTree(rec.id, rec.cargoType);
                auto order = make_unique<DeliveryOrder>(rec.id, shipment);

                if (rec.status == "В дорозі") {
                    order->setState(make_unique<InTransitState>());
                }
                else if (rec.status == "Прибув") {
                    order->setState(make_unique<ArrivedState>());
                }
                else if (rec.status == "Доставлено") {
                    order->setState(make_unique<DeliveredState>());
                }
                else if (rec.status == "Скасовано") {
                    order->setState(make_unique<CanceledState>());
                }

                if (customerEnabled) order->getSubject().attach(customerObs);
                if (accountingEnabled) order->getSubject().attach(accountingObs);
                if (adminEnabled) order->getSubject().attach(adminObs);

                activeOrders.push_back(move(order));
            }
            cout << "  Ієрархії вантажів та статуси успішно відновлено.\n";
        }

        while (true) {
            printHeader("ГОЛОВНЕ МЕНЮ — ЛОГІСТИЧНА СИСТЕМА");
            cout << "  Користувач: " << user->getName()
                << " | Роль: " << user->getRole() << "\n\n";

            cout << "  1. Створити нове замовлення\n";
            cout << "  2. Редагувати замовлення\n";       
            cout << "  3. Змінити статус доставки\n";
            cout << "  4. Переглянути ієрархію вантажів\n";
            cout << "  5. Калькулятор тарифів\n";
            cout << "  6. Експорт вантажу в JSON\n";
            cout << "  7. Налаштування сповіщень\n";
            cout << "  8. Усі замовлення (база даних)\n";
            if (user->isAdmin()) {
                cout << "  9. Реєстр унікальних ID\n";
                cout << " 10. Створити обліковий запис\n";
            }
            cout << "  0. Вийти\n\n";

            int maxChoice = user->isAdmin() ? 10 : 8;
            int choice = inputInt("Ваш вибір: ", 0, maxChoice);

            switch (choice) {
            case 1: menuCreateOrder();         break;
            case 2: menuEditOrder();           break;   
            case 3: menuChangeStatus();        break;
            case 4: menuViewCargo();           break;
            case 5: menuCalculateTariff();     break;
            case 6: menuExportJson();          break;
            case 7: menuToggleNotifications(); break;
            case 8: menuViewAllOrders();       break;
            case 10: menuCreateUser();         break;
            case 9: menuViewRegistry();        break;
            case 0:
                cout << "\n  До побачення!\n\n";
                return;
            }

            cout << "\n  Натисніть Enter для продовження...";
            cin.ignore(numeric_limits<streamsize>::max(), '\n');
            cin.get();
        }
    }
};

// ============================================================
//  MAIN
// ============================================================
int main() {
    SetConsoleCP(1251);
    SetConsoleOutputCP(1251);
    cout << "\n";
    cout << "  =============================================\n";
    cout << "   ІНФОРМАЦІЙНА СИСТЕМА ЛОГІСТИКИ \n";
    cout << "  =============================================\n";

    auto users = loadUsers("users.txt");
    cout << "  Завантажено " << users.size() << " облікових записів.\n";

    unique_ptr<User> currentUser;
    int attempts = 0;
    while (!currentUser && attempts < 3) {
        cout << "\n  ---- Авторизація (" << (attempts + 1) << "/3) ----\n";
        currentUser = authenticate(users);
        if (!currentUser) {
            cout << "  [!] Невірний логін або пароль.\n";
            ++attempts;
        }
    }
    if (!currentUser) {
        cout << "\n  [!] Перевищено кількість спроб. Систему закрито.\n\n";
        return 1;
    }

    cout << "\n  Ласкаво просимо, " << currentUser->getName()
        << "! (Роль: " << currentUser->getRole() << ")\n";

    MenuController menu(currentUser.get());
    menu.run();

    return 0;
}
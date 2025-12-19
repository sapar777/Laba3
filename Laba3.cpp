#include <iostream>
#include <string>
#include <vector>
#include <memory>
#include <stdexcept>
#include <algorithm>
#include <iomanip>
#include <limits>

// Базовый класс исключений
class TransportCompanyException : public std::runtime_error {
public:
    TransportCompanyException(const std::string& message)
        : std::runtime_error(message) {}
};

class TariffException : public TransportCompanyException {
public:
    TariffException(const std::string& message)
        : TransportCompanyException(message) {}
};

// ================================
// ШАБЛОН STRATEGY: Интерфейс стратегии расчета цены
// ================================
class IPriceCalculationStrategy {
public:
    virtual ~IPriceCalculationStrategy() = default;
    virtual double calculateFinalPrice(double basePrice) const = 0;
    virtual std::string getDescription() const = 0;
    virtual std::unique_ptr<IPriceCalculationStrategy> clone() const = 0;
};

// ================================
// Конкретные стратегии
// ================================

// Стратегия 1: Стандартная цена (без скидки)
class StandardPriceStrategy : public IPriceCalculationStrategy {
public:
    double calculateFinalPrice(double basePrice) const override {
        if (basePrice < 0) {
            throw TariffException("Базовая цена не может быть отрицательной");
        }
        return basePrice;
    }

    std::string getDescription() const override {
        return "Без скидки";
    }

    std::unique_ptr<IPriceCalculationStrategy> clone() const override {
        return std::make_unique<StandardPriceStrategy>(*this);
    }
};

// Стратегия 2: Цена со скидкой (фиксированный процент)
class DiscountPriceStrategy : public IPriceCalculationStrategy {
private:
    double discountPercent_;

public:
    explicit DiscountPriceStrategy(double discountPercent)
        : discountPercent_(discountPercent) {
        if (discountPercent < 0 || discountPercent > 100) {
            throw TariffException("Скидка должна быть в диапазоне 0-100%");
        }
    }

    double calculateFinalPrice(double basePrice) const override {
        if (basePrice < 0) {
            throw TariffException("Базовая цена не может быть отрицательной");
        }
        return basePrice * (1 - discountPercent_ / 100.0);
    }

    std::string getDescription() const override {
        return "Со скидкой " + std::to_string(static_cast<int>(discountPercent_)) + "%";
    }

    double getDiscountPercent() const { return discountPercent_; }

    std::unique_ptr<IPriceCalculationStrategy> clone() const override {
        return std::make_unique<DiscountPriceStrategy>(*this);
    }
};

// ================================
// Класс Тариф (Context в шаблоне Strategy)
// ================================
class Tariff {
private:
    std::string name_;
    double basePrice_;
    std::unique_ptr<IPriceCalculationStrategy> priceStrategy_;

public:
    // Конструктор
    Tariff(const std::string& name, double basePrice,
        std::unique_ptr<IPriceCalculationStrategy> strategy)
        : name_(name), basePrice_(basePrice), priceStrategy_(std::move(strategy)) {
        validate();
    }

    // Конструктор копирования (глубокое копирование стратегии)
    Tariff(const Tariff& other)
        : name_(other.name_), basePrice_(other.basePrice_) {
        if (other.priceStrategy_) {
            priceStrategy_ = other.priceStrategy_->clone();
        }
    }

    // Оператор присваивания
    Tariff& operator=(const Tariff& other) {
        if (this != &other) {
            name_ = other.name_;
            basePrice_ = other.basePrice_;
            if (other.priceStrategy_) {
                priceStrategy_ = other.priceStrategy_->clone();
            }
        }
        return *this;
    }

    // Валидация данных
    void validate() const {
        if (name_.empty()) {
            throw TariffException("Название тарифа не может быть пустым");
        }
        if (basePrice_ < 0) {
            throw TariffException("Цена не может быть отрицательной");
        }
        if (!priceStrategy_) {
            throw TariffException("Стратегия расчета цены не установлена");
        }
    }

    // Методы доступа
    std::string getName() const { return name_; }
    double getBasePrice() const { return basePrice_; }

    // Получение финальной цены (делегируется стратегии)
    double getFinalPrice() const {
        return priceStrategy_->calculateFinalPrice(basePrice_);
    }

    // Изменение стратегии (возможность менять стратегию на лету)
    void setPriceStrategy(std::unique_ptr<IPriceCalculationStrategy> strategy) {
        if (!strategy) {
            throw TariffException("Стратегия не может быть пустой");
        }
        priceStrategy_ = std::move(strategy);
    }

    // Получение информации о стратегии
    std::string getStrategyDescription() const {
        return priceStrategy_->getDescription();
    }

    // Отображение информации о тарифе
    void displayInfo() const {
        std::cout << std::left
            << std::setw(20) << name_
            << std::setw(15) << std::fixed << std::setprecision(2) << basePrice_
            << std::setw(35) << getStrategyDescription()
            << std::setw(15) << getFinalPrice()
            << std::endl;
    }

    // Изменение базовой цены
    void setBasePrice(double price) {
        if (price < 0) {
            throw TariffException("Цена не может быть отрицательной");
        }
        basePrice_ = price;
    }

    // Изменение названия
    void setName(const std::string& name) {
        if (name.empty()) {
            throw TariffException("Название не может быть пустым");
        }
        name_ = name;
    }
};

// ================================
// Класс Фирма грузоперевозок
// ================================
class TransportCompany {
private:
    std::string name_;
    std::vector<std::shared_ptr<Tariff>> tariffs_;

public:
    // Конструктор с фиксированным названием DessanCargo
    TransportCompany() : name_("DessanCargo") {}

    // Метод добавления нового тарифа (требование задания)
    void addTariff(std::shared_ptr<Tariff> tariff) {
        if (!tariff) {
            throw TariffException("Нельзя добавить пустой тариф");
        }

        // Проверка на уникальность имени
        auto it = std::find_if(tariffs_.begin(), tariffs_.end(),
            [&tariff](const std::shared_ptr<Tariff>& t) {
                return t->getName() == tariff->getName();
            });

        if (it != tariffs_.end()) {
            throw TariffException("Тариф с именем '" + tariff->getName() + "' уже существует");
        }

        tariffs_.push_back(tariff);
        std::cout << "Тариф '" << tariff->getName() << "' успешно добавлен в DessanCargo." << std::endl;
    }

    // Метод поиска тарифа с минимальной стоимостью (требование задания)
    std::shared_ptr<Tariff> findCheapestTariff() const {
        if (tariffs_.empty()) {
            throw TariffException("Список тарифов пуст");
        }

        auto cheapest = std::min_element(tariffs_.begin(), tariffs_.end(),
            [](const std::shared_ptr<Tariff>& a, const std::shared_ptr<Tariff>& b) {
                return a->getFinalPrice() < b->getFinalPrice();
            });

        return *cheapest;
    }

    // Отображение всех тарифов
    void displayAllTariffs() const {
        if (tariffs_.empty()) {
            std::cout << "\nСписок тарифов пуст." << std::endl;
            return;
        }

        std::cout << "\n" << std::string(100, '=') << std::endl;
        std::cout << "                     ТАРИФЫ КОМПАНИИ " << name_ << std::endl;
        std::cout << std::string(100, '=') << std::endl;
        std::cout << std::left
            << std::setw(20) << "НАЗВАНИЕ ТАРИФА"
            << std::setw(15) << "БАЗОВАЯ ЦЕНА"
            << std::setw(35) << "СТРАТЕГИЯ РАСЧЕТА"
            << std::setw(15) << "ИТОГОВАЯ ЦЕНА"
            << std::endl;
        std::cout << std::string(85, '-') << std::endl;

        for (const auto& tariff : tariffs_) {
            tariff->displayInfo();
        }
        std::cout << std::string(85, '-') << std::endl;
    }

    // Поиск тарифа по имени (с учетом регистра)
    std::shared_ptr<Tariff> findTariffByName(const std::string& name) const {
        auto it = std::find_if(tariffs_.begin(), tariffs_.end(),
            [&name](const std::shared_ptr<Tariff>& t) {
                return t->getName() == name;
            });

        return (it != tariffs_.end()) ? *it : nullptr;
    }

    // Поиск тарифа по имени (без учета регистра)
    std::shared_ptr<Tariff> findTariffByNameIgnoreCase(const std::string& name) const {
        std::string nameLower = name;
        std::transform(nameLower.begin(), nameLower.end(), nameLower.begin(), ::tolower);

        for (const auto& tariff : tariffs_) {
            std::string tariffNameLower = tariff->getName();
            std::transform(tariffNameLower.begin(), tariffNameLower.end(), tariffNameLower.begin(), ::tolower);

            if (tariffNameLower == nameLower) {
                return tariff;
            }
        }

        return nullptr;
    }

    // Удаление тарифа
    bool removeTariff(const std::string& name) {
        auto it = std::remove_if(tariffs_.begin(), tariffs_.end(),
            [&name](const std::shared_ptr<Tariff>& t) {
                return t->getName() == name;
            });

        if (it != tariffs_.end()) {
            tariffs_.erase(it, tariffs_.end());
            return true;
        }
        return false;
    }

    // Получение информации о компании
    std::string getName() const { return name_; }
    size_t getTariffCount() const { return tariffs_.size(); }

    // Генерация отчета
    void generateReport() const {
        std::cout << "\n" << std::string(60, '=') << std::endl;
        std::cout << "              ОТЧЕТ КОМПАНИИ " << name_ << std::endl;
        std::cout << std::string(60, '=') << std::endl;

        if (tariffs_.empty()) {
            std::cout << "Нет данных для отчета." << std::endl;
            return;
        }

        // Находим самый дешевый и самый дорогой тариф
        auto cheapest = findCheapestTariff();
        auto mostExpensive = std::max_element(tariffs_.begin(), tariffs_.end(),
            [](const std::shared_ptr<Tariff>& a, const std::shared_ptr<Tariff>& b) {
                return a->getFinalPrice() < b->getFinalPrice();
            });

        // Считаем статистику
        int withDiscount = 0;
        double totalBase = 0;
        double totalFinal = 0;
        double maxDiscount = 0;

        for (const auto& tariff : tariffs_) {
            totalBase += tariff->getBasePrice();
            totalFinal += tariff->getFinalPrice();

            // Проверяем, есть ли скидка
            std::string desc = tariff->getStrategyDescription();
            if (desc.find("скидк") != std::string::npos || desc.find("%") != std::string::npos) {
                withDiscount++;

                // Пытаемся извлечь процент скидки
                double base = tariff->getBasePrice();
                double final = tariff->getFinalPrice();
                if (base > 0) {
                    double discount = 100 * (base - final) / base;
                    if (discount > maxDiscount) {
                        maxDiscount = discount;
                    }
                }
            }
        }

        std::cout << "Общее количество тарифов: " << tariffs_.size() << std::endl;
        std::cout << "Тарифов со скидкой: " << withDiscount << std::endl;
        std::cout << "Самый дешевый тариф: " << cheapest->getName()
            << " (" << cheapest->getFinalPrice() << " руб.)" << std::endl;
        std::cout << "Самый дорогой тариф: " << (*mostExpensive)->getName()
            << " (" << (*mostExpensive)->getFinalPrice() << " руб.)" << std::endl;
        std::cout << "Средняя базовая цена: " << std::fixed << std::setprecision(2)
            << (totalBase / tariffs_.size()) << " руб." << std::endl;
        std::cout << "Средняя итоговая цена: " << (totalFinal / tariffs_.size()) << " руб." << std::endl;
        std::cout << "Максимальная скидка: " << std::fixed << std::setprecision(1)
            << maxDiscount << "%" << std::endl;
        std::cout << std::string(60, '=') << std::endl;
    }
};

// ================================
// Вспомогательные функции для ввода
// ================================
double getValidatedDouble(const std::string& prompt, double min = 0, double max = 1000000) {
    double value;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value && value >= min && value <= max) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return value;
        }
        std::cout << "Ошибка: введите число от " << min << " до " << max << std::endl;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

int getValidatedInt(const std::string& prompt, int min = 0, int max = 100) {
    int value;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value && value >= min && value <= max) {
            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
            return value;
        }
        std::cout << "Ошибка: введите целое число от " << min << " до " << max << std::endl;
        std::cin.clear();
        std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
    }
}

std::string getValidatedString(const std::string& prompt) {
    std::string input;
    while (true) {
        std::cout << prompt;
        std::getline(std::cin, input);
        if (!input.empty()) {
            return input;
        }
        std::cout << "Ошибка: ввод не может быть пустым" << std::endl;
    }
}

// ================================
// Фабрика для создания стратегий (без сезонной скидки)
// ================================
std::unique_ptr<IPriceCalculationStrategy> createPriceStrategy() {
    std::cout << "\n" << std::string(50, '-') << std::endl;
    std::cout << "ВЫБОР СТРАТЕГИИ РАСЧЕТА ЦЕНЫ" << std::endl;
    std::cout << std::string(50, '-') << std::endl;
    std::cout << "1. Без скидки" << std::endl;
    std::cout << "2. Цена со скидкой" << std::endl;
    std::cout << "3. Вернуться в главное меню" << std::endl;

    int choice = getValidatedInt("\nВыберите тип стратегии (1-3): ", 1, 3);

    if (choice == 3) {
        return nullptr;
    }

    switch (choice) {
    case 1:
        return std::make_unique<StandardPriceStrategy>();

    case 2: {
        double discount = getValidatedDouble("Введите процент скидки (0-100): ", 0, 100);
        return std::make_unique<DiscountPriceStrategy>(discount);
    }

    default:
        throw TariffException("Неверный выбор стратегии");
    }
}

// ================================
// Предзаполненные тарифы для DessanCargo (с английскими названиями)
// ================================
void initializeDemoTariffs(TransportCompany& company) {
    try {
        // Тариф 1: Стандартный (Economy)
        auto tariff1 = std::make_shared<Tariff>(
            "Economy",          // Английское название
            5000,
            std::make_unique<StandardPriceStrategy>()
        );
        company.addTariff(tariff1);

        // Тариф 2: Со скидкой (Standard)
        auto tariff2 = std::make_shared<Tariff>(
            "Standard",         // Английское название
            8000,
            std::make_unique<DiscountPriceStrategy>(10)
        );
        company.addTariff(tariff2);

        // Тариф 3: Премиум (Premium)
        auto tariff3 = std::make_shared<Tariff>(
            "Premium",          // Английское название
            15000,
            std::make_unique<DiscountPriceStrategy>(15)
        );
        company.addTariff(tariff3);

        // Тариф 4: Экспресс доставка (Express)
        auto tariff4 = std::make_shared<Tariff>(
            "Express",          // Английское название
            12000,
            std::make_unique<DiscountPriceStrategy>(5)
        );
        company.addTariff(tariff4);

        // Тариф 5: Международный (International)
        auto tariff5 = std::make_shared<Tariff>(
            "International",    // Английское название
            25000,
            std::make_unique<DiscountPriceStrategy>(12)
        );
        company.addTariff(tariff5);

    }
    catch (const TariffException& e) {
        std::cout << "Ошибка при создании демо-тарифов: " << e.what() << std::endl;
    }
}

// ================================
// Главное меню программы
// ================================
void displayMainMenu() {
    std::cout << "\n" << std::string(60, '=') << std::endl;
    std::cout << "         СИСТЕМА УПРАВЛЕНИЯ DESSANCARGO" << std::endl;
    std::cout << std::string(60, '=') << std::endl;
    std::cout << "1. Показать все тарифы" << std::endl;
    std::cout << "2. Добавить новый тариф" << std::endl;
    std::cout << "3. Найти самый дешевый тариф" << std::endl;
    std::cout << "4. Изменить стратегию расчета для тарифа" << std::endl;
    std::cout << "5. Удалить тариф" << std::endl;
    std::cout << "6. Сгенерировать отчет" << std::endl;
    std::cout << "7. Показать информацию о компании" << std::endl;
    std::cout << "8. Выход" << std::endl;
    std::cout << std::string(60, '-') << std::endl;
}

// ================================
// Основная функция программы
// ================================
int main() {
    setlocale(LC_ALL, "Russian");
    std::cout << std::string(70, '*') << std::endl;
    std::cout << "           ДОБРО ПОЖАЛОВАТЬ В DESSANCARGO!" << std::endl;
    std::cout << std::string(70, '*') << std::endl;

    try {
        // Создание компании с фиксированным названием DessanCargo
        TransportCompany company;
        std::cout << "\nКомпания '" << company.getName() << "' успешно инициализирована!" << std::endl;

        // Предзаполнение демо-тарифами с английскими названиями
        std::cout << "\nЗагружаем демонстрационные тарифы..." << std::endl;
        initializeDemoTariffs(company);

        bool running = true;
        while (running) {
            displayMainMenu();
            int choice = getValidatedInt("Выберите действие (1-8): ", 1, 8);

            switch (choice) {
            case 1: // Показать все тарифы
                company.displayAllTariffs();
                break;

            case 2: { // Добавить новый тариф
                std::cout << "\n" << std::string(50, '-') << std::endl;
                std::cout << "ДОБАВЛЕНИЕ НОВОГО ТАРИФА" << std::endl;
                std::cout << std::string(50, '-') << std::endl;

                std::string name = getValidatedString("Введите название тарифа: ");
                double price = getValidatedDouble("Введите базовую цену: ");

                auto strategy = createPriceStrategy();
                if (!strategy) {
                    std::cout << "Добавление тарифа отменено." << std::endl;
                    break;
                }

                try {
                    auto tariff = std::make_shared<Tariff>(name, price, std::move(strategy));
                    company.addTariff(tariff);
                }
                catch (const TariffException& e) {
                    std::cout << "Ошибка при добавлении тарифа: " << e.what() << std::endl;
                }
                break;
            }

            case 3: { // Найти самый дешевый тариф
                try {
                    auto cheapest = company.findCheapestTariff();
                    std::cout << "\n" << std::string(60, '=') << std::endl;
                    std::cout << "        САМЫЙ ДЕШЕВЫЙ ТАРИФ DESSANCARGO" << std::endl;
                    std::cout << std::string(60, '=') << std::endl;
                    std::cout << "Название: " << cheapest->getName() << std::endl;
                    std::cout << "Базовая цена: " << cheapest->getBasePrice() << " руб." << std::endl;
                    std::cout << "Стратегия расчета: " << cheapest->getStrategyDescription() << std::endl;
                    std::cout << "Итоговая цена: " << cheapest->getFinalPrice() << " руб." << std::endl;
                    std::cout << std::string(60, '=') << std::endl;
                }
                catch (const TariffException& e) {
                    std::cout << "Ошибка: " << e.what() << std::endl;
                }
                break;
            }

            case 4: { // Изменить стратегию расчета
                std::cout << "\n" << std::string(50, '-') << std::endl;
                std::cout << "ИЗМЕНЕНИЕ СТРАТЕГИИ РАСЧЕТА" << std::endl;
                std::cout << std::string(50, '-') << std::endl;

                std::string name = getValidatedString("Введите название тарифа: ");

                // Используем поиск без учета регистра
                auto tariff = company.findTariffByNameIgnoreCase(name);
                if (!tariff) {
                    std::cout << "\n✗ Тариф '" << name << "' не найден!" << std::endl;
                    continue; // Исправлено: continue вместо return 0
                }

                std::cout << "\n✓ Тариф найден!" << std::endl;
                std::cout << "Текущая информация о тарифе:" << std::endl;
                std::cout << "Название: " << tariff->getName() << std::endl;
                std::cout << "Базовая цена: " << tariff->getBasePrice() << " руб." << std::endl;
                std::cout << "Текущая стратегия: " << tariff->getStrategyDescription() << std::endl;
                std::cout << "Текущая итоговая цена: " << tariff->getFinalPrice() << " руб." << std::endl;

                auto newStrategy = createPriceStrategy();
                if (!newStrategy) {
                    std::cout << "Изменение стратегии отменено." << std::endl;
                    break;
                }

                try {
                    tariff->setPriceStrategy(std::move(newStrategy));
                    std::cout << "\n✓ Стратегия успешно изменена!" << std::endl;
                    std::cout << "Новая стратегия: " << tariff->getStrategyDescription() << std::endl;
                    std::cout << "Новая итоговая цена: " << tariff->getFinalPrice() << " руб." << std::endl;
                }
                catch (const TariffException& e) {
                    std::cout << "Ошибка: " << e.what() << std::endl;
                }
                break;
            }

            case 5: { // Удалить тариф
                std::cout << "\n" << std::string(50, '-') << std::endl;
                std::cout << "УДАЛЕНИЕ ТАРИФА" << std::endl;
                std::cout << std::string(50, '-') << std::endl;

                std::string name = getValidatedString("Введите название тарифа для удаления: ");

                if (company.removeTariff(name)) {
                    std::cout << "✓ Тариф успешно удален!" << std::endl;
                }
                else {
                    std::cout << "✗ Тариф не найден!" << std::endl;
                }
                break;
            }

            case 6: // Сгенерировать отчет
                company.generateReport();
                break;

            case 7: { // Показать информацию о компании
                std::cout << "\n" << std::string(60, '=') << std::endl;
                std::cout << "          ИНФОРМАЦИЯ О КОМПАНИИ" << std::endl;
                std::cout << std::string(60, '=') << std::endl;
                std::cout << "Название: " << company.getName() << std::endl;
                std::cout << "Количество тарифов: " << company.getTariffCount() << std::endl;
                std::cout << "Специализация: Грузоперевозки" << std::endl;
                std::cout << std::string(60, '=') << std::endl;
                break;
            }

            case 8: // Выход
                running = false;
                std::cout << "\n" << std::string(70, '*') << std::endl;
                std::cout << "  БЛАГОДАРИМ ЗА ИСПОЛЬЗОВАНИЕ СИСТЕМЫ DESSANCARGO!" << std::endl;
                std::cout << "                 До новых встреч!" << std::endl;
                std::cout << std::string(70, '*') << std::endl;
                break;

            default:
                std::cout << "Неверный выбор!" << std::endl;
            }
        }

    }
    catch (const std::exception& e) {
        std::cerr << "\n✗ Критическая ошибка: " << e.what() << std::endl;
        return 1;
    }

    return 0;
}
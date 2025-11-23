#include <iostream>
#include <string>
#include <vector>
#include <thread>
#include <mutex>
#include <atomic>
#include <iomanip>
#include <sstream>
#include <cmath>

#include <SFML/Graphics.hpp>
#include <cpr/cpr.h>
#include <nlohmann/json.hpp>

using json = nlohmann::json;

// --- Глобальні змінні ---
double btc_price = 0.0;
double eth_price = 0.0;
double sol_price = 0.0;
double ton_price = 0.0;

std::mutex price_mutex;
std::atomic<bool> is_updating(false);

// --- Функція запиту ---
void fetchPrices() {
    is_updating = true;
    std::string url = "https://api.coingecko.com/api/v3/simple/price?ids=bitcoin,ethereum,solana,the-open-network&vs_currencies=usd";
    cpr::Response r = cpr::Get(cpr::Url{url}, cpr::Header{{"User-Agent", "Mozilla/5.0"}});

    if (r.status_code == 200) {
        try {
            json data = json::parse(r.text);
            std::lock_guard<std::mutex> lock(price_mutex);
            btc_price = data["bitcoin"]["usd"];
            eth_price = data["ethereum"]["usd"];
            sol_price = data["solana"]["usd"];
            ton_price = data["the-open-network"]["usd"];
        } catch (const std::exception& e) {
            std::cerr << "Parse error: " << e.what() << std::endl;
        }
    }
    is_updating = false;
}

std::string formatPrice(std::string name, double price) {
    std::stringstream ss;
    ss << name << ": $" << std::fixed << std::setprecision(3) << price;
    return ss.str();
}

int main() {
    sf::RenderWindow window(sf::VideoMode(600, 350), "Crypto Tracker Arch (Real Spin)");
    window.setFramerateLimit(60);

    sf::Font font;
    if (!font.loadFromFile("arial.ttf")) {
        if (!font.loadFromFile("/usr/share/fonts/TTF/DejaVuSans.ttf")) {
             return 1;
        }
    }

    sf::Text textDisplay;
    textDisplay.setFont(font);
    textDisplay.setCharacterSize(24);
    textDisplay.setFillColor(sf::Color::White);
    textDisplay.setPosition(20, 20);

    sf::Text timerText;
    timerText.setFont(font);
    timerText.setCharacterSize(16);
    timerText.setFillColor(sf::Color(150, 150, 150));
    timerText.setPosition(20, 300);

    // --- НАЛАШТУВАННЯ МОНЕТИ ---

    float coinRadius = 50.0f;
    float realThickness = 7.0f; // Тоненька монета

    // Форма основи
    sf::CircleShape coinShape(coinRadius);
    coinShape.setOrigin(coinRadius, coinRadius);
    coinShape.setPointCount(100); // Дуже гладенька

    // Символ $
    sf::Text coinSymbol;
    coinSymbol.setFont(font);
    coinSymbol.setString("$");
    coinSymbol.setCharacterSize(85);
    coinSymbol.setStyle(sf::Text::Bold);

    sf::FloatRect textRect = coinSymbol.getLocalBounds();
    coinSymbol.setOrigin(textRect.left + textRect.width/2.0f,
                         textRect.top  + textRect.height/2.0f);

    sf::Vector2f centerPos(450, 175);

    // Кольори
    sf::Color goldFront(255, 223, 0);     // Яскравий перед
    sf::Color goldBack(218, 165, 32);     // Тьмяніший зад
    sf::Color goldEdge(160, 120, 10);     // Темне ребро

    sf::Clock updateClock;
    sf::Clock animationClock; // Годинник для розрахунку dt анімації
    float updateInterval = 20.0f;
    float timeSinceLastUpdate = updateInterval;

    // Кут обертання
    float angle = 0.0f;

    while (window.isOpen()) {
        sf::Event event;
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) window.close();
        }

        // Розрахунок часу
        float dt = animationClock.restart().asSeconds();
        timeSinceLastUpdate += dt;

        // Обертаємо монету (швидкість 3 радіана на секунду)
        angle += 3.0f * dt;

        // Оновлення даних раз на хвилину
        if (timeSinceLastUpdate >= updateInterval) {
            timeSinceLastUpdate = 0.0f;
            std::thread(fetchPrices).detach();
        }

        // Текст цін
        std::string displayString;
        {
            std::lock_guard<std::mutex> lock(price_mutex);
            displayString += formatPrice("BTC", btc_price) + "\n\n";
            displayString += formatPrice("ETH", eth_price) + "\n\n";
            displayString += formatPrice("SOL", sol_price) + "\n\n";
            displayString += formatPrice("TON", ton_price);
        }
        textDisplay.setString(displayString);

        if (is_updating) {
            timerText.setString("Status: Updating...");
            timerText.setFillColor(sf::Color::Yellow);
        } else {
            int secondsLeft = static_cast<int>(updateInterval - timeSinceLastUpdate);
            timerText.setString("Next update in: " + std::to_string(std::max(0, secondsLeft)) + "s");
            timerText.setFillColor(sf::Color(150, 150, 150));
        }

        window.clear(sf::Color(30, 30, 30));
        window.draw(textDisplay);
        window.draw(timerText);

        // --- ЛОГІКА 3D ОБЕРТАННЯ ---

        // scaleX: від 1 (перед) до 0 (бік) до -1 (зад)
        float scaleX = std::cos(angle);

        // Визначаємо, чи дивимось ми на передню частину
        // Якщо scaleX > 0 -> Перед (Орел)
        // Якщо scaleX < 0 -> Зад (Решка)
        bool isFront = (scaleX > 0);

        // Малюємо "шари" для товщини
        int layers = 8; // Менше шарів для тонкої монети

        // Початкова і кінцева точка по глибині (Z)
        float startZ = -realThickness / 2.0f;
        float endZ   =  realThickness / 2.0f;

        for (int i = 0; i <= layers; ++i) {
            float percent = (float)i / layers;
            float zPos = startZ + (endZ - startZ) * percent;

            // Проекція 3D -> 2D (зсув по X залежно від кута повороту)
            float xOffset = zPos * std::sin(angle);

            coinShape.setPosition(centerPos.x + xOffset, centerPos.y);

            // Завжди малюємо позитивний масштаб (форму), бо колір міняємо вручну
            coinShape.setScale(std::abs(scaleX), 1.0f);

            // Останній шар - це "поверхня" (перед або зад)
            if (i == layers) {
                if (isFront) {
                    // --- ОРЕЛ ---
                    coinShape.setFillColor(goldFront);
                    coinShape.setOutlineThickness(2);
                    coinShape.setOutlineColor(goldEdge);
                } else {
                    // --- РЕШКА ---
                    coinShape.setFillColor(goldBack);
                    coinShape.setOutlineThickness(2);
                    coinShape.setOutlineColor(goldEdge);
                }
            } else {
                // --- РЕБРО ---
                coinShape.setFillColor(goldEdge);
                coinShape.setOutlineThickness(0);
            }

            window.draw(coinShape);

            // Малюємо символ $ ТІЛЬКИ якщо це передня сторона і останній шар
            if (i == layers && isFront) {
                // Трохи висуваємо символ вперед
                float symbolOffset = (realThickness / 2.0f + 1.0f) * std::sin(angle);

                coinSymbol.setPosition(centerPos.x + symbolOffset, centerPos.y);
                coinSymbol.setScale(scaleX, 1.0f); // Символ стискається разом з монетою
                coinSymbol.setFillColor(sf::Color(184, 134, 11)); // Темне золото

                // Малюємо, тільки якщо монета не ребром (щоб не миготіло)
                if (scaleX > 0.05f) {
                    window.draw(coinSymbol);
                }
            }
        }

        window.display();
    }

    return 0;
}
// CGT 215 Final Project Beta: Pac-Man
// Mahina Yasutake
//
// A self-contained SFML recreation of one Pac-Man-style maze. The game uses
// vector shapes and procedurally generated sound effects, so the only runtime
// asset is the included Arial font.

#include <SFML/Audio.hpp>
#include <SFML/Graphics.hpp>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <limits>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace {
constexpr int Rows = 21;
constexpr int Columns = 21;
constexpr int TileSize = 28;
constexpr int HudHeight = 78;
constexpr int WindowWidth = Columns * TileSize;
constexpr int WindowHeight = HudHeight + Rows * TileSize;
constexpr int TunnelRow = 11;
constexpr float PlayerSpeed = 112.0f;
constexpr float GhostSpeed = 88.0f;
constexpr float FrightenedSpeed = 70.0f;
constexpr float PowerDuration = 7.0f;
constexpr float FreezeDuration = 5.0f;
constexpr float Pi = 3.14159265358979323846f;

const std::array<std::string, Rows> LevelLayout = {
    "#####################",
    "#o........#........o#",
    "#.###.###.#.###.###.#",
    "#...................#",
    "#.###.#.#####.#.###.#",
    "#.....#...#...#.....#",
    "#####.###.#.###.#####",
    "#.....#.......#.....#",
    "#.###.#.## ##.#.###.#",
    "#.....#.#   #.#.....#",
    "#####.#.# G #.#.#####",
    "......#.#GGG#.#......",
    "#####.#.#####.#.#####",
    "#.........P.........#",
    "#.###.###.#.###.###.#",
    "#o.F#.....#.....#..o#",
    "###.#.#.#####.#.#.###",
    "#.....#...#...#.....#",
    "#.#######.#.#######.#",
    "#...................#",
    "#####################",
};

enum class Direction { None, Up, Down, Left, Right };
enum class Phase { Ready, Playing, Dying, Won, GameOver, Paused };

struct GridPosition {
    int row = 0;
    int column = 0;
};

sf::Vector2f directionVector(Direction direction) {
    switch (direction) {
    case Direction::Up: return {0.0f, -1.0f};
    case Direction::Down: return {0.0f, 1.0f};
    case Direction::Left: return {-1.0f, 0.0f};
    case Direction::Right: return {1.0f, 0.0f};
    default: return {0.0f, 0.0f};
    }
}

Direction opposite(Direction direction) {
    switch (direction) {
    case Direction::Up: return Direction::Down;
    case Direction::Down: return Direction::Up;
    case Direction::Left: return Direction::Right;
    case Direction::Right: return Direction::Left;
    default: return Direction::None;
    }
}

GridPosition moved(GridPosition tile, Direction direction) {
    switch (direction) {
    case Direction::Up: --tile.row; break;
    case Direction::Down: ++tile.row; break;
    case Direction::Left: --tile.column; break;
    case Direction::Right: ++tile.column; break;
    default: break;
    }
    return tile;
}

float distanceSquared(sf::Vector2f first, sf::Vector2f second) {
    const float x = first.x - second.x;
    const float y = first.y - second.y;
    return x * x + y * y;
}

class SoundEffects {
public:
    SoundEffects() {
        createTone(pelletBuffer_, {{880.0f, 0.045f}}, 0.20f);
        createTone(powerBuffer_, {{240.0f, 0.10f}, {360.0f, 0.11f}}, 0.28f);
        createTone(ghostBuffer_, {{900.0f, 0.07f}, {1300.0f, 0.10f}}, 0.30f);
        createTone(fruitBuffer_, {{650.0f, 0.08f}, {850.0f, 0.08f}, {1100.0f, 0.12f}}, 0.28f);
        createTone(freezeBuffer_, {{1050.0f, 0.08f}, {780.0f, 0.08f}, {520.0f, 0.20f}}, 0.30f);
        createTone(deathBuffer_, {{520.0f, 0.12f}, {390.0f, 0.12f}, {260.0f, 0.20f}, {130.0f, 0.28f}}, 0.32f);
        createTone(winBuffer_, {{520.0f, 0.10f}, {660.0f, 0.10f}, {780.0f, 0.10f}, {1040.0f, 0.28f}}, 0.28f);

        pellet_.setBuffer(pelletBuffer_);
        power_.setBuffer(powerBuffer_);
        ghost_.setBuffer(ghostBuffer_);
        fruit_.setBuffer(fruitBuffer_);
        freeze_.setBuffer(freezeBuffer_);
        death_.setBuffer(deathBuffer_);
        win_.setBuffer(winBuffer_);
    }

    void pellet() { pellet_.play(); }
    void power() { power_.play(); }
    void ghost() { ghost_.play(); }
    void fruit() { fruit_.play(); }
    void freeze() { freeze_.play(); }
    void death() { death_.play(); }
    void win() { win_.play(); }

private:
    static void createTone(sf::SoundBuffer& buffer,
        const std::vector<std::pair<float, float>>& notes, float volume) {
        constexpr unsigned int SampleRate = 44100;
        std::vector<sf::Int16> samples;
        float phase = 0.0f;

        for (const auto& note : notes) {
            const std::size_t count = static_cast<std::size_t>(note.second * SampleRate);
            for (std::size_t index = 0; index < count; ++index) {
                const float progress = static_cast<float>(index) / static_cast<float>(std::max<std::size_t>(1, count - 1));
                const float envelope = std::min(1.0f, progress * 18.0f) * std::max(0.0f, (1.0f - progress) * 5.0f);
                phase += 2.0f * Pi * note.first / static_cast<float>(SampleRate);
                const float wave = std::sin(phase) * 0.78f + std::sin(phase * 2.0f) * 0.22f;
                samples.push_back(static_cast<sf::Int16>(wave * envelope * volume * 32767.0f));
            }
        }
        buffer.loadFromSamples(samples.data(), samples.size(), 1, SampleRate);
    }

    sf::SoundBuffer pelletBuffer_;
    sf::SoundBuffer powerBuffer_;
    sf::SoundBuffer ghostBuffer_;
    sf::SoundBuffer fruitBuffer_;
    sf::SoundBuffer freezeBuffer_;
    sf::SoundBuffer deathBuffer_;
    sf::SoundBuffer winBuffer_;
    sf::Sound pellet_;
    sf::Sound power_;
    sf::Sound ghost_;
    sf::Sound fruit_;
    sf::Sound freeze_;
    sf::Sound death_;
    sf::Sound win_;
};

struct Player {
    sf::Vector2f position;
    Direction direction = Direction::Left;
    Direction requestedDirection = Direction::Left;
};

struct Ghost {
    sf::Vector2f position;
    sf::Vector2f startPosition;
    sf::Color color;
    GridPosition scatterTarget;
    Direction direction = Direction::Up;
    float respawnProtection = 0.0f;
    int personality = 0;
};

class PacManGame {
public:
    PacManGame()
        : window_(sf::VideoMode(WindowWidth, WindowHeight), "CGT 215 Final Project - Pac-Man Beta"),
          random_(std::random_device{}()) {
        window_.setFramerateLimit(60);
        window_.setKeyRepeatEnabled(false);

        if (!font_.loadFromFile("arial.ttf")) {
            valid_ = false;
            return;
        }

        configureText(hudText_, 21, sf::Color::White);
        configureText(helpText_, 14, sf::Color(205, 205, 205));
        configureText(centerText_, 30, sf::Color::Yellow);
        centerText_.setStyle(sf::Text::Bold);

        validateLevel();
        resetGame();
    }

    int run() {
        if (!valid_) {
            return EXIT_FAILURE;
        }

        sf::Clock clock;
        float accumulator = 0.0f;
        constexpr float FixedStep = 1.0f / 120.0f;

        while (window_.isOpen()) {
            processEvents();
            const float elapsed = std::min(clock.restart().asSeconds(), 0.10f);
            accumulator += elapsed;
            while (accumulator >= FixedStep) {
                update(FixedStep);
                accumulator -= FixedStep;
            }
            draw();
        }
        return EXIT_SUCCESS;
    }

private:
    void configureText(sf::Text& text, unsigned int size, sf::Color color) {
        text.setFont(font_);
        text.setCharacterSize(size);
        text.setFillColor(color);
    }

    void validateLevel() {
        for (const std::string& row : LevelLayout) {
            if (row.size() != Columns) {
                valid_ = false;
            }
        }
    }

    sf::Vector2f tileCenter(GridPosition tile) const {
        return {
            tile.column * static_cast<float>(TileSize) + TileSize / 2.0f,
            HudHeight + tile.row * static_cast<float>(TileSize) + TileSize / 2.0f,
        };
    }

    GridPosition nearestTile(sf::Vector2f position) const {
        return {
            static_cast<int>(std::round((position.y - HudHeight - TileSize / 2.0f) / TileSize)),
            static_cast<int>(std::round((position.x - TileSize / 2.0f) / TileSize)),
        };
    }

    bool isInside(GridPosition tile) const {
        return tile.row >= 0 && tile.row < Rows && tile.column >= 0 && tile.column < Columns;
    }

    bool isWall(GridPosition tile) const {
        if (tile.row == TunnelRow && (tile.column < 0 || tile.column >= Columns)) {
            return false;
        }
        if (!isInside(tile)) {
            return true;
        }
        return maze_[tile.row][tile.column] == '#';
    }

    bool canMove(GridPosition tile, Direction direction) const {
        if (direction == Direction::None) {
            return false;
        }
        return !isWall(moved(tile, direction));
    }

    bool nearCenter(const sf::Vector2f& position, GridPosition tile, float threshold) const {
        const sf::Vector2f center = tileCenter(tile);
        return std::abs(position.x - center.x) <= threshold && std::abs(position.y - center.y) <= threshold;
    }

    bool approachingCenter(const sf::Vector2f& position, GridPosition tile,
        Direction direction, float threshold) const {
        if (!nearCenter(position, tile, threshold)) {
            return false;
        }
        const sf::Vector2f center = tileCenter(tile);
        switch (direction) {
        case Direction::Left: return position.x >= center.x;
        case Direction::Right: return position.x <= center.x;
        case Direction::Up: return position.y >= center.y;
        case Direction::Down: return position.y <= center.y;
        default: return true;
        }
    }

    void wrapTunnel(sf::Vector2f& position) const {
        const GridPosition tile = nearestTile(position);
        if (tile.row != TunnelRow) {
            return;
        }
        if (position.x < -TileSize / 2.0f) {
            position.x = WindowWidth + TileSize / 2.0f;
        } else if (position.x > WindowWidth + TileSize / 2.0f) {
            position.x = -TileSize / 2.0f;
        }
    }

    void resetGame() {
        score_ = 0;
        lives_ = 3;
        resetLevel();
    }

    void resetLevel() {
        maze_ = LevelLayout;
        remainingPellets_ = 0;
        totalPellets_ = 0;
        freezeVisible_ = false;
        freezeCollected_ = false;
        fruitVisible_ = false;
        fruitSpawned_ = false;
        fruitTimer_ = 0.0f;
        freezeTimer_ = 0.0f;
        powerTimer_ = 0.0f;
        ghostCombo_ = 0;
        ghostStarts_.clear();

        for (int row = 0; row < Rows; ++row) {
            for (int column = 0; column < Columns; ++column) {
                const char cell = maze_[row][column];
                if (cell == '.' || cell == 'o') {
                    ++remainingPellets_;
                    ++totalPellets_;
                } else if (cell == 'P') {
                    playerStart_ = {row, column};
                    maze_[row][column] = ' ';
                } else if (cell == 'G') {
                    ghostStarts_.push_back({row, column});
                    maze_[row][column] = ' ';
                } else if (cell == 'F') {
                    freezeTile_ = {row, column};
                    maze_[row][column] = ' ';
                }
            }
        }

        fruitTile_ = playerStart_;
        createGhosts();
        resetPositions();
        phase_ = Phase::Ready;
        phaseTimer_ = 1.8f;
    }

    void createGhosts() {
        ghosts_.clear();
        const std::array<sf::Color, 4> colors = {
            sf::Color(240, 45, 45),
            sf::Color(255, 120, 180),
            sf::Color(50, 220, 235),
            sf::Color(255, 155, 40),
        };
        const std::array<GridPosition, 4> targets = {
            GridPosition{0, Columns - 1},
            GridPosition{0, 0},
            GridPosition{Rows - 1, Columns - 1},
            GridPosition{Rows - 1, 0},
        };

        for (std::size_t index = 0; index < 4 && index < ghostStarts_.size(); ++index) {
            Ghost ghost;
            ghost.startPosition = tileCenter(ghostStarts_[index]);
            ghost.position = ghost.startPosition;
            ghost.color = colors[index];
            ghost.scatterTarget = targets[index];
            ghost.personality = static_cast<int>(index);
            ghost.direction = index % 2 == 0 ? Direction::Up : Direction::Left;
            ghosts_.push_back(ghost);
        }
    }

    void resetPositions() {
        player_.position = tileCenter(playerStart_);
        player_.direction = Direction::Left;
        player_.requestedDirection = Direction::Left;
        for (std::size_t index = 0; index < ghosts_.size(); ++index) {
            ghosts_[index].position = ghosts_[index].startPosition;
            ghosts_[index].direction = index % 2 == 0 ? Direction::Up : Direction::Left;
            ghosts_[index].respawnProtection = 1.0f + static_cast<float>(index) * 0.25f;
        }
    }

    void processEvents() {
        sf::Event event{};
        while (window_.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                window_.close();
            }
            if (event.type != sf::Event::KeyPressed) {
                continue;
            }

            switch (event.key.code) {
            case sf::Keyboard::Escape:
                window_.close();
                break;
            case sf::Keyboard::Up:
            case sf::Keyboard::W:
                player_.requestedDirection = Direction::Up;
                break;
            case sf::Keyboard::Down:
            case sf::Keyboard::S:
                player_.requestedDirection = Direction::Down;
                break;
            case sf::Keyboard::Left:
            case sf::Keyboard::A:
                player_.requestedDirection = Direction::Left;
                break;
            case sf::Keyboard::Right:
            case sf::Keyboard::D:
                player_.requestedDirection = Direction::Right;
                break;
            case sf::Keyboard::P:
                if (phase_ == Phase::Playing) {
                    phase_ = Phase::Paused;
                } else if (phase_ == Phase::Paused) {
                    phase_ = Phase::Playing;
                }
                break;
            case sf::Keyboard::R:
                resetGame();
                break;
            case sf::Keyboard::Enter:
            case sf::Keyboard::Space:
                if (phase_ == Phase::Won || phase_ == Phase::GameOver) {
                    resetGame();
                }
                break;
            default:
                break;
            }
        }
    }

    void update(float deltaTime) {
        animationTime_ += deltaTime;

        if (phase_ == Phase::Paused || phase_ == Phase::Won || phase_ == Phase::GameOver) {
            return;
        }

        if (phase_ == Phase::Ready || phase_ == Phase::Dying) {
            phaseTimer_ -= deltaTime;
            if (phaseTimer_ <= 0.0f) {
                if (phase_ == Phase::Dying) {
                    resetPositions();
                    phase_ = Phase::Ready;
                    phaseTimer_ = 1.2f;
                } else {
                    phase_ = Phase::Playing;
                }
            }
            return;
        }

        powerTimer_ = std::max(0.0f, powerTimer_ - deltaTime);
        freezeTimer_ = std::max(0.0f, freezeTimer_ - deltaTime);
        if (powerTimer_ == 0.0f) {
            ghostCombo_ = 0;
        }
        if (fruitVisible_) {
            fruitTimer_ -= deltaTime;
            if (fruitTimer_ <= 0.0f) {
                fruitVisible_ = false;
            }
        }
        for (Ghost& ghost : ghosts_) {
            ghost.respawnProtection = std::max(0.0f, ghost.respawnProtection - deltaTime);
        }

        updatePlayer(deltaTime);
        collectItems();
        updateBonuses();
        updateGhosts(deltaTime);
        checkGhostCollisions();
    }

    void updatePlayer(float deltaTime) {
        wrapTunnel(player_.position);
        GridPosition tile = nearestTile(player_.position);
        const float step = PlayerSpeed * deltaTime + 0.3f;

        if (isInside(tile) && approachingCenter(player_.position, tile, player_.direction, step)) {
            player_.position = tileCenter(tile);
            if (canMove(tile, player_.requestedDirection)) {
                player_.direction = player_.requestedDirection;
            }
            if (!canMove(tile, player_.direction)) {
                player_.direction = Direction::None;
            }
        }

        player_.position += directionVector(player_.direction) * (PlayerSpeed * deltaTime);
        wrapTunnel(player_.position);
    }

    GridPosition ghostTarget(const Ghost& ghost) const {
        const GridPosition playerTile = nearestTile(player_.position);
        if (ghost.personality == 0) {
            return playerTile;
        }
        if (ghost.personality == 1) {
            GridPosition target = playerTile;
            for (int count = 0; count < 4; ++count) {
                target = moved(target, player_.direction);
            }
            return target;
        }
        if (ghost.personality == 2) {
            GridPosition target = playerTile;
            target.column += player_.direction == Direction::Right ? 3 : player_.direction == Direction::Left ? -3 : 0;
            target.row += player_.direction == Direction::Down ? 3 : player_.direction == Direction::Up ? -3 : 0;
            return target;
        }

        const GridPosition ghostTile = nearestTile(ghost.position);
        const int distance = std::abs(ghostTile.row - playerTile.row) + std::abs(ghostTile.column - playerTile.column);
        return distance < 6 ? ghost.scatterTarget : playerTile;
    }

    Direction chooseGhostDirection(const Ghost& ghost, GridPosition tile) {
        const std::array<Direction, 4> allDirections = {
            Direction::Up, Direction::Left, Direction::Down, Direction::Right,
        };
        std::vector<Direction> choices;
        for (Direction direction : allDirections) {
            if (canMove(tile, direction) && direction != opposite(ghost.direction)) {
                choices.push_back(direction);
            }
        }
        if (choices.empty()) {
            for (Direction direction : allDirections) {
                if (canMove(tile, direction)) {
                    choices.push_back(direction);
                }
            }
        }
        if (choices.empty()) {
            return Direction::None;
        }

        const GridPosition target = ghostTarget(ghost);
        Direction bestDirection = choices.front();
        int bestDistance = powerTimer_ > 0.0f ? std::numeric_limits<int>::min() : std::numeric_limits<int>::max();
        std::uniform_int_distribution<int> noise(0, 3);

        for (Direction direction : choices) {
            const GridPosition next = moved(tile, direction);
            int distance = std::abs(next.row - target.row) + std::abs(next.column - target.column);
            distance += noise(random_);
            if (powerTimer_ > 0.0f) {
                if (distance > bestDistance) {
                    bestDistance = distance;
                    bestDirection = direction;
                }
            } else if (distance < bestDistance) {
                bestDistance = distance;
                bestDirection = direction;
            }
        }
        return bestDirection;
    }

    void updateGhosts(float deltaTime) {
        if (freezeTimer_ > 0.0f) {
            return;
        }

        for (Ghost& ghost : ghosts_) {
            wrapTunnel(ghost.position);
            GridPosition tile = nearestTile(ghost.position);
            const float speed = powerTimer_ > 0.0f ? FrightenedSpeed : GhostSpeed;
            const float step = speed * deltaTime + 0.3f;
            if (isInside(tile) && approachingCenter(ghost.position, tile, ghost.direction, step)) {
                ghost.position = tileCenter(tile);
                ghost.direction = chooseGhostDirection(ghost, tile);
            }
            ghost.position += directionVector(ghost.direction) * (speed * deltaTime);
            wrapTunnel(ghost.position);
        }
    }

    void collectItems() {
        const GridPosition tile = nearestTile(player_.position);
        if (!isInside(tile) || !nearCenter(player_.position, tile, TileSize * 0.38f)) {
            return;
        }

        char& cell = maze_[tile.row][tile.column];
        if (cell == '.') {
            cell = ' ';
            score_ += 10;
            --remainingPellets_;
            sounds_.pellet();
        } else if (cell == 'o') {
            cell = ' ';
            score_ += 50;
            --remainingPellets_;
            powerTimer_ = PowerDuration;
            ghostCombo_ = 0;
            for (Ghost& ghost : ghosts_) {
                ghost.direction = opposite(ghost.direction);
            }
            sounds_.power();
        }

        if (freezeVisible_ && tile.row == freezeTile_.row && tile.column == freezeTile_.column) {
            freezeVisible_ = false;
            freezeCollected_ = true;
            freezeTimer_ = FreezeDuration;
            score_ += 100;
            sounds_.freeze();
        }

        if (fruitVisible_ && tile.row == fruitTile_.row && tile.column == fruitTile_.column) {
            fruitVisible_ = false;
            score_ += 500;
            sounds_.fruit();
        }

        if (remainingPellets_ <= 0) {
            phase_ = Phase::Won;
            sounds_.win();
        }
    }

    void updateBonuses() {
        const int eaten = totalPellets_ - remainingPellets_;
        // Reveal the proposed bonus early enough that it is guaranteed to be
        // part of a normal beta play session instead of a late-game surprise.
        if (!freezeCollected_ && !freezeVisible_ && eaten >= 11) {
            freezeVisible_ = true;
        }
        if (!fruitSpawned_ && eaten >= totalPellets_ / 2) {
            fruitSpawned_ = true;
            fruitVisible_ = true;
            fruitTimer_ = 12.0f;
        }
    }

    void checkGhostCollisions() {
        const float collisionDistance = TileSize * 0.62f;
        for (Ghost& ghost : ghosts_) {
            if (ghost.respawnProtection > 0.0f ||
                distanceSquared(player_.position, ghost.position) > collisionDistance * collisionDistance) {
                continue;
            }

            if (powerTimer_ > 0.0f) {
                ++ghostCombo_;
                score_ += 100 * (1 << std::min(ghostCombo_, 4));
                ghost.position = ghost.startPosition;
                ghost.direction = Direction::Up;
                ghost.respawnProtection = 2.0f;
                sounds_.ghost();
            } else {
                --lives_;
                sounds_.death();
                if (lives_ <= 0) {
                    phase_ = Phase::GameOver;
                } else {
                    phase_ = Phase::Dying;
                    phaseTimer_ = 1.1f;
                }
                return;
            }
        }
    }

    void draw() {
        window_.clear(sf::Color::Black);
        drawHud();
        drawMaze();
        drawItems();
        drawPlayer();
        drawGhosts();
        drawOverlay();
        window_.display();
    }

    void drawHud() {
        std::ostringstream status;
        status << "SCORE  " << score_ << "      LIVES  " << lives_ << "      PELLETS  " << remainingPellets_;
        hudText_.setString(status.str());
        hudText_.setPosition(14.0f, 8.0f);
        window_.draw(hudText_);

        std::string effect;
        sf::Color effectColor = sf::Color(190, 190, 190);
        if (freezeTimer_ > 0.0f) {
            effect = "GHOST FREEZE: " + std::to_string(static_cast<int>(std::ceil(freezeTimer_))) + "s";
            effectColor = sf::Color(90, 235, 255);
        } else if (powerTimer_ > 0.0f) {
            effect = "POWER MODE: " + std::to_string(static_cast<int>(std::ceil(powerTimer_))) + "s";
            effectColor = sf::Color(120, 160, 255);
        } else {
            effect = "Arrow keys / WASD move    P pauses    R restarts";
        }
        helpText_.setString(effect);
        helpText_.setFillColor(effectColor);
        helpText_.setPosition(14.0f, 43.0f);
        window_.draw(helpText_);
    }

    void drawMaze() {
        sf::RectangleShape wall({static_cast<float>(TileSize - 2), static_cast<float>(TileSize - 2)});
        wall.setFillColor(sf::Color(8, 28, 115));
        wall.setOutlineColor(sf::Color(45, 95, 255));
        wall.setOutlineThickness(1.5f);

        for (int row = 0; row < Rows; ++row) {
            for (int column = 0; column < Columns; ++column) {
                if (maze_[row][column] == '#') {
                    wall.setPosition(column * static_cast<float>(TileSize) + 1.0f,
                        HudHeight + row * static_cast<float>(TileSize) + 1.0f);
                    window_.draw(wall);
                }
            }
        }
    }

    void drawItems() {
        sf::CircleShape pellet(2.5f);
        pellet.setOrigin(2.5f, 2.5f);
        pellet.setFillColor(sf::Color(255, 235, 190));
        sf::CircleShape powerPellet(7.0f);
        powerPellet.setOrigin(7.0f, 7.0f);
        powerPellet.setFillColor(sf::Color::White);

        for (int row = 0; row < Rows; ++row) {
            for (int column = 0; column < Columns; ++column) {
                const sf::Vector2f center = tileCenter({row, column});
                if (maze_[row][column] == '.') {
                    pellet.setPosition(center);
                    window_.draw(pellet);
                } else if (maze_[row][column] == 'o') {
                    const float pulse = 0.82f + std::sin(animationTime_ * 7.0f) * 0.18f;
                    powerPellet.setScale(pulse, pulse);
                    powerPellet.setPosition(center);
                    window_.draw(powerPellet);
                }
            }
        }

        if (freezeVisible_) {
            drawFreezeBonus(tileCenter(freezeTile_));
        }
        if (fruitVisible_) {
            drawFruit(tileCenter(fruitTile_));
        }
    }

    void drawFreezeBonus(sf::Vector2f center) {
        sf::CircleShape glow(10.0f, 4);
        glow.setOrigin(10.0f, 10.0f);
        glow.setPosition(center);
        glow.setRotation(45.0f);
        glow.setFillColor(sf::Color(45, 210, 255));
        glow.setOutlineColor(sf::Color::White);
        glow.setOutlineThickness(2.0f);
        const float pulse = 0.92f + std::sin(animationTime_ * 8.0f) * 0.10f;
        glow.setScale(pulse, pulse);
        window_.draw(glow);

        sf::RectangleShape line({15.0f, 2.0f});
        line.setOrigin(7.5f, 1.0f);
        line.setPosition(center);
        line.setFillColor(sf::Color::White);
        for (float angle : {0.0f, 60.0f, 120.0f}) {
            line.setRotation(angle);
            window_.draw(line);
        }
    }

    void drawFruit(sf::Vector2f center) {
        sf::CircleShape cherry(7.0f);
        cherry.setOrigin(7.0f, 7.0f);
        cherry.setFillColor(sf::Color(230, 20, 45));
        cherry.setPosition(center.x - 5.0f, center.y + 3.0f);
        window_.draw(cherry);
        cherry.setPosition(center.x + 6.0f, center.y + 1.0f);
        window_.draw(cherry);

        sf::Vertex stems[] = {
            sf::Vertex({center.x - 5.0f, center.y - 3.0f}, sf::Color::Green),
            sf::Vertex({center.x + 1.0f, center.y - 13.0f}, sf::Color::Green),
            sf::Vertex({center.x + 6.0f, center.y - 5.0f}, sf::Color::Green),
            sf::Vertex({center.x + 1.0f, center.y - 13.0f}, sf::Color::Green),
        };
        window_.draw(stems, 4, sf::Lines);
    }

    float playerRotation() const {
        switch (player_.direction) {
        case Direction::Down: return 90.0f;
        case Direction::Left: return 180.0f;
        case Direction::Up: return 270.0f;
        default: return 0.0f;
        }
    }

    void drawPlayer() {
        if (phase_ == Phase::Dying && static_cast<int>(phaseTimer_ * 12.0f) % 2 == 0) {
            return;
        }

        sf::CircleShape body(11.5f, 40);
        body.setOrigin(11.5f, 11.5f);
        body.setPosition(player_.position);
        body.setFillColor(sf::Color(255, 225, 0));
        window_.draw(body);

        const float mouthAmount = 4.0f + std::abs(std::sin(animationTime_ * 10.0f)) * 7.0f;
        sf::ConvexShape mouth(3);
        mouth.setPoint(0, player_.position);
        mouth.setPoint(1, player_.position + sf::Vector2f(14.0f, -mouthAmount));
        mouth.setPoint(2, player_.position + sf::Vector2f(14.0f, mouthAmount));
        mouth.setFillColor(sf::Color::Black);
        mouth.setOrigin(player_.position);
        mouth.setPosition(player_.position);
        mouth.setRotation(playerRotation());
        window_.draw(mouth);
    }

    void drawGhostBody(const Ghost& ghost, sf::Color color) {
        const sf::Vector2f center = ghost.position;
        sf::CircleShape head(11.0f, 30);
        head.setOrigin(11.0f, 11.0f);
        head.setPosition(center.x, center.y - 3.0f);
        head.setFillColor(color);
        window_.draw(head);

        sf::RectangleShape body({22.0f, 12.0f});
        body.setOrigin(11.0f, 2.0f);
        body.setPosition(center);
        body.setFillColor(color);
        window_.draw(body);

        for (int foot = -1; foot <= 1; ++foot) {
            sf::CircleShape circle(4.0f, 12);
            circle.setOrigin(4.0f, 4.0f);
            circle.setFillColor(color);
            circle.setPosition(center.x + foot * 7.0f, center.y + 10.0f);
            window_.draw(circle);
        }

        const sf::Vector2f pupilOffset = directionVector(ghost.direction) * 2.0f;
        for (float xOffset : {-5.0f, 5.0f}) {
            sf::CircleShape eye(3.5f, 16);
            eye.setOrigin(3.5f, 3.5f);
            eye.setFillColor(sf::Color::White);
            eye.setPosition(center.x + xOffset, center.y - 5.0f);
            window_.draw(eye);
            sf::CircleShape pupil(1.7f, 12);
            pupil.setOrigin(1.7f, 1.7f);
            pupil.setFillColor(sf::Color(20, 45, 150));
            pupil.setPosition(center.x + xOffset + pupilOffset.x, center.y - 5.0f + pupilOffset.y);
            window_.draw(pupil);
        }
    }

    void drawGhosts() {
        for (const Ghost& ghost : ghosts_) {
            sf::Color color = ghost.color;
            if (powerTimer_ > 0.0f && ghost.respawnProtection <= 0.0f) {
                const bool flashing = powerTimer_ < 2.0f && static_cast<int>(powerTimer_ * 7.0f) % 2 == 0;
                color = flashing ? sf::Color::White : sf::Color(35, 55, 210);
            }
            if (freezeTimer_ > 0.0f) {
                color = sf::Color(75, 215, 255);
            }
            drawGhostBody(ghost, color);
        }
    }

    void centerText(sf::Text& text, float y) {
        const sf::FloatRect bounds = text.getLocalBounds();
        text.setOrigin(bounds.left + bounds.width / 2.0f, bounds.top + bounds.height / 2.0f);
        text.setPosition(WindowWidth / 2.0f, y);
    }

    void drawOverlay() {
        std::string message;
        sf::Color color = sf::Color::Yellow;
        if (phase_ == Phase::Ready) {
            message = "READY!";
        } else if (phase_ == Phase::Paused) {
            message = "PAUSED\nPress P to continue";
            color = sf::Color::White;
        } else if (phase_ == Phase::Won) {
            message = "LEVEL COMPLETE!\nPress ENTER to play again";
            color = sf::Color(255, 230, 60);
        } else if (phase_ == Phase::GameOver) {
            message = "GAME OVER\nPress ENTER to try again";
            color = sf::Color(255, 80, 80);
        } else {
            return;
        }

        sf::RectangleShape shade({static_cast<float>(WindowWidth), 92.0f});
        shade.setFillColor(sf::Color(0, 0, 0, 205));
        shade.setPosition(0.0f, HudHeight + Rows * TileSize / 2.0f - 46.0f);
        window_.draw(shade);

        centerText_.setString(message);
        centerText_.setFillColor(color);
        centerText(centerText_, HudHeight + Rows * TileSize / 2.0f);
        window_.draw(centerText_);
    }

    sf::RenderWindow window_;
    sf::Font font_;
    sf::Text hudText_;
    sf::Text helpText_;
    sf::Text centerText_;
    SoundEffects sounds_;
    std::mt19937 random_;
    bool valid_ = true;

    std::array<std::string, Rows> maze_{};
    Player player_;
    std::vector<Ghost> ghosts_;
    std::vector<GridPosition> ghostStarts_;
    GridPosition playerStart_;
    GridPosition freezeTile_;
    GridPosition fruitTile_;

    Phase phase_ = Phase::Ready;
    float phaseTimer_ = 0.0f;
    float animationTime_ = 0.0f;
    float powerTimer_ = 0.0f;
    float freezeTimer_ = 0.0f;
    float fruitTimer_ = 0.0f;
    int score_ = 0;
    int lives_ = 3;
    int remainingPellets_ = 0;
    int totalPellets_ = 0;
    int ghostCombo_ = 0;
    bool freezeVisible_ = false;
    bool freezeCollected_ = false;
    bool fruitVisible_ = false;
    bool fruitSpawned_ = false;
};
} // namespace

int main() {
    PacManGame game;
    return game.run();
}

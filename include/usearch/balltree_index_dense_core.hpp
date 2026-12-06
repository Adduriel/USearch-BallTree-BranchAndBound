
#pragma once

template <typename key_at = default_key_t, typename compressed_slot_at = default_slot_t> class index_dense_gt {
  public:
    using vector_key_t = key_at;
    using key_t = vector_key_t;
    using compressed_slot_t = compressed_slot_at;
    using distance_t = distance_punned_t;
    using metric_t = metric_punned_t;

    struct member_t {
        vector_key_t key;
        compressed_slot_t slot;
    };

    struct match_t {
        member_t member;
        distance_t distance;
    };

    struct add_result_t {
        bool success = true;

        explicit operator bool() const noexcept { return success; }
    };

    struct search_result_t {
        std::vector<match_t> matches;
        std::size_t count = 0;
        std::size_t visited_members = 0;
        std::size_t computed_distances = 0;

        explicit operator bool() const noexcept { return true; }

        std::size_t size() const noexcept { return matches.size(); }

        bool empty() const noexcept { return matches.empty(); }

        match_t const& operator[](std::size_t i) const { return matches.at(i); }

        match_t const& at(std::size_t i) const { return matches.at(i); }
    };

  private:
    struct state_t {
        std::vector<Punto> points;
        std::vector<vector_key_t> keys;
        std::unordered_set<vector_key_t> used_keys;
        std::unique_ptr<BallTree> tree;
    };

    std::unique_ptr<state_t> state_;
    metric_t metric_;
    index_dense_config_t config_;

    static double distance_squared_(Punto const& a, Punto const& b) {
        double sum = 0.0;

        for (std::size_t i = 0; i < a.size(); ++i) {
            double delta = static_cast<double>(a[i]) - static_cast<double>(b[i]);

            sum += delta * delta;
        }

        return sum;
    }

  public:
    index_dense_gt() : state_(std::make_unique<state_t>()) {}

    index_dense_gt(index_dense_gt&&) = default;
    index_dense_gt& operator=(index_dense_gt&&) = default;

    index_dense_gt(index_dense_gt const&) = delete;
    index_dense_gt& operator=(index_dense_gt const&) = delete;

    struct state_result_t {
        index_dense_gt index;
        error_t error;

        explicit operator bool() const noexcept { return !error; }

        state_result_t failed(error_t message) noexcept {
            error = std::move(message);
            return std::move(*this);
        }

        operator index_dense_gt&&() && {
            if (error) {
                usearch_raise_runtime_error(error.what());
            }

            return std::move(index);
        }
    };

    static state_result_t make(metric_t metric = {}, index_dense_config_t config = {},
                               vector_key_t free_key = default_free_value<vector_key_t>(), index_limits_t limits = {}) {
        (void)free_key;

        if (metric.missing()) {
            return state_result_t{}.failed("Ball Tree: missing metric");
        }

        if (metric.scalar_kind() != scalar_kind_t::f32_k || metric.metric_kind() != metric_kind_t::l2sq_k) {
            return state_result_t{}.failed("Ball Tree supports only float32 L2 squared");
        }

        error_t error = config.validate();

        if (error) {
            return state_result_t{}.failed(std::move(error));
        }

        state_result_t result;

        result.index.metric_ = std::move(metric);
        result.index.config_ = config;

        if (limits.members > 0) {
            result.index.reserve(limits.members);
        }

        return result;
    }

    explicit operator bool() const noexcept { return state_ != nullptr; }

    void reserve(std::size_t capacity) {
        state_->points.reserve(capacity);
        state_->keys.reserve(capacity);
        state_->used_keys.reserve(capacity);
    }

    std::size_t size() const noexcept { return state_->points.size(); }

    std::size_t capacity() const noexcept { return state_->points.capacity(); }

    std::size_t dimensions() const noexcept { return metric_.dimensions(); }

    metric_t const& metric() const noexcept { return metric_; }

    metric_kind_t metric_kind() const noexcept { return metric_.metric_kind(); }

    scalar_kind_t scalar_kind() const noexcept { return metric_.scalar_kind(); }

    bool built() const noexcept { return state_->tree != nullptr; }

    add_result_t add(vector_key_t key, float const* vector) {
        if (!vector) {
            return {false};
        }

        if (state_->used_keys.find(key) != state_->used_keys.end()) {
            return {false};
        }

        if (state_->points.size() >= static_cast<std::size_t>(std::numeric_limits<int>::max())) {
            return {false};
        }

        Punto point(vector, vector + metric_.dimensions());

        for (float value : point) {
            if (!std::isfinite(value)) {
                return {false};
            }
        }

        state_->tree.reset();

        state_->points.push_back(std::move(point));
        state_->keys.push_back(key);
        state_->used_keys.insert(key);

        return {};
    }

    void build() {
        state_->tree.reset();

        if (state_->points.empty()) {
            return;
        }

        state_->tree = std::make_unique<BallTree>(state_->points, 32);
    }

    search_result_t search(float const* vector, std::size_t wanted) const {
        search_result_t result;

        if (!vector || wanted == 0 || state_->points.empty()) {
            return result;
        }

        if (!state_->tree) {
            throw std::runtime_error("Ball Tree not built: call build() first");
        }

        if (wanted > static_cast<std::size_t>(std::numeric_limits<int>::max())) {
            throw std::runtime_error("Requested k exceeds Ball Tree limit");
        }

        Punto query(vector, vector + metric_.dimensions());

        for (float value : query) {
            if (!std::isfinite(value)) {
                throw std::runtime_error("Invalid query: NaN or Inf");
            }
        }

        std::vector<int> ids = state_->tree->buscar(query, static_cast<int>(wanted));

        result.matches.reserve(ids.size());

        for (int id : ids) {
            if (id < 0 || static_cast<std::size_t>(id) >= state_->points.size()) {
                throw std::runtime_error("Ball Tree returned invalid ID");
            }

            std::size_t slot = static_cast<std::size_t>(id);

            double d = distance_squared_(query, state_->points[slot]);

            result.matches.push_back(
                {{state_->keys[slot], static_cast<compressed_slot_t>(slot)}, static_cast<distance_t>(d)});
        }

        result.count = result.matches.size();

        return result;
    }

    void clear() {
        state_->tree.reset();
        state_->points.clear();
        state_->keys.clear();
        state_->used_keys.clear();
    }

    void reset() { state_ = std::make_unique<state_t>(); }
};

class InstanceBuffer {
public:
  void Upload(std::span<const GpuInstance> instances);

  void Bind(GLuint binding) const;

  std::size_t count() const;
  std::size_t capacity() const;

private:
  Buffer buffer_;

  std::size_t count_ = 0;
  std::size_t capacity_ = 0;
};
class Question
  DATA_PATH = Rails.root.join("config", "questions.yml")

  attr_reader :id, :prompt, :choices

  def initialize(attributes = {})
    attrs = attributes.to_h.symbolize_keys
    @id = attrs[:id].to_s
    @prompt = attrs[:prompt]
    @choices = Array(attrs[:choices]).map(&:to_s)
  end

  def answer
    choices.sample
  end

  def self.all
    @all ||= load_records
  end

  def self.find(id)
    all.find { |question| question.id == id.to_s }
  end

  def self.load_records
    data = YAML.safe_load_file(DATA_PATH, aliases: false) || []
    data.map { |attributes| new(attributes) }
  end
  private_class_method :load_records
end
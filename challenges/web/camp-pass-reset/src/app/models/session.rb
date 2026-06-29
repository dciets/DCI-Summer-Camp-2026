require "digest"

class Session < ApplicationRecord
	MAX_AGE = 10.minutes

	default_scope { where("created_at >= ?", MAX_AGE.ago) }

	attribute :uid, :string, default: -> { SecureRandom.uuid }
  attribute :step, :integer, default: 1

	def to_param
		uid
	end

	def question
		@question ||= Question.find(step)
	end

	def answer
		choices = question.choices
		choices[Digest::SHA1.hexdigest(uid).to_i(16) % choices.length]
	end

	def check_answer!(attempt)
		if attempt == answer
			update!(step: step + 1)
		else
			false
		end
	end
end

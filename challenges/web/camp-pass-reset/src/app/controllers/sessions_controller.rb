class SessionsController < ApplicationController
  before_action :set_session, only: %i[ show edit update ]

  # GET /sessions
  def index
  end

  # GET /sessions/1
  def show
    if @session.step > Question.all.size
      render plain: (ENV["FLAG"] || "flag{unset}")
    end
  end

  # GET /sessions/new
  def new
    @session = Session.new
  end

  # POST /sessions
  def create
    @session = Session.new

    if @session.save
      redirect_to @session, notice: "Recovery session created. Complete each verification step to restore account access."
    else
      render :new, status: :unprocessable_content
    end
  end

  # PATCH/PUT /sessions/1
  def update
    if @session.check_answer!(session_params)
      redirect_to @session, notice: "Verification accepted. Continue to the next step.", status: :see_other
    else
      Rails.cache.write("session_update_fail", '1', expires_in: Session::MAX_AGE)
      # go back to step 1 if the answer is wrong
      @session.update(step: 1)
      flash[:notice] = "Verification failed. The recovery sequence has been reset."
      redirect_to "/"
    end
  end

  private
    # Use callbacks to share common setup or constraints between actions.
    def set_session
      @session = Session.find_by!(uid: params.expect(:uid))
    end

    # Only allow a list of trusted parameters through.
    def session_params
      params.expect(:commit)
    end
end
